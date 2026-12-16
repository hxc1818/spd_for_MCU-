// Wave 39 lane C: the save/load stack (Dungeon::saveAll/loadGame/loadLevel),
// the GamesInProgress slot metadata and one InterlevelScene descend.
//
// WHAT THIS PINS
//  1. Dungeon::saveAll() writes game%d/game.dat plus depth%d.dat through
//     FileUtils (the HAL stub filesystem), and GamesInProgress::check()
//     reads the slot metadata back: depth, hero class, challenges, seed,
//     version and last-played.
//  2. The hero round-trips through Bundle: after Dungeon::resetRun() and
//     Dungeon::loadGame() the hero is back with its class, level, HP/HT and
//     the run's seed/depth.
//  3. The level round-trips through Bundle: Dungeon::loadLevel() restores the
//     registered class for the depth (the starter saves as the real
//     SewerLevel identity), the same size, map and room count.
//  4. InterlevelScene DESCEND: with a pre-generated depth-2 level on disk,
//     the scene's synchronous loading thread saves the depth-1 state, loads
//     depth 2 and switches the hero onto the destination transition.
//  5. Rankings' file-backed save()/load() round-trips one Record.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "hal/hal.h"
#include "hal_stub.h"

#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/GamesInProgress.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Rankings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDSettings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/RegularLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/SewerLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/LevelTransition.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/InterlevelScene.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/utils/FileUtils.h"

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace levels = game::levels;
namespace features = levels::features;
namespace scenes = game::scenes;
namespace watabou = spd::game::com::watabou;

using game::Dungeon;
using game::GamesInProgress;
using game::Rankings;
using game::actors::hero::HeroClass;
using levels::Level;
using levels::Terrain;
using watabou::noosa::Game;

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const char* what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what);
		++g_failures;
	}
}

void checkEq(long long got, long long want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %lld, want %lld)\n", what, got,
		             want);
		++g_failures;
	}
}

uint32_t hashMap(const Level& level) {
	uint32_t h = 2166136261u;
	for (const int32_t v : level.map) {
		h ^= static_cast<uint32_t>(v);
		h *= 16777619u;
	}
	h ^= static_cast<uint32_t>(level.width());
	h *= 16777619u;
	h ^= static_cast<uint32_t>(level.height());
	return h;
}

// The depth-2 file: a real SewerLevel (the class newLevel() builds for depth
// 2), painted 9x9 with a wall border and one REGULAR_EXIT transition on the
// centre cell. Constructing it directly keeps its registry entry linked; the
// full generated floor is not used because Level::findPrizeItem() is a stub.
spd::Ref<levels::SewerLevel> makeFakeLevel() {
	auto level = spd::makeRef<levels::SewerLevel>();
	level->setSize(9, 9);
	for (int y = 0; y < 9; y++) {
		for (int x = 0; x < 9; x++) {
			const bool border = x == 0 || y == 0 || x == 8 || y == 8;
			level->map[static_cast<size_t>(x + y * 9)] =
				border ? Terrain::WALL : Terrain::EMPTY;
		}
	}
	level->buildFlagMaps();
	level->cleanWalls();

	auto transition = spd::makeRef<features::LevelTransition>(
		*level, 40, features::LevelTransition::Type::REGULAR_EXIT);
	transition->set(3, 3, 5, 5);
	transition->destDepth = 2;
	transition->destBranch = 0;
	transition->destType = features::LevelTransition::Type::REGULAR_EXIT;
	level->transitions.add(transition);
	return level;
}

}  // namespace

int main() {
	hal_stub_reset_display();
	hal_stub_reset_input();
	hal_display_init(480, 320);

	// The save layer: every slot file lives under a fresh scratch directory.
	hal_stub_files_reset("spd_wave39_save_load");
	watabou::utils::FileUtils::setDefaultFileProperties(
		watabou::utils::FileUtils::FileType::Local, spd::String(""));

	// ------------------------------------------------- 1: a run and its save
	Dungeon::resetRun();
	GamesInProgress::slotStates.clear();
	GamesInProgress::curSlot = 1;
	GamesInProgress::selectedClass = HeroClass::WARRIOR;
	Dungeon::seed = 0x39C0DE;
	Dungeon::challenges = 0;
	Dungeon::depth = 1;
	Dungeon::branch = 0;

	const spd::Ref<levels::RegularLevel> starter =
		Dungeon::newGame(HeroClass::WARRIOR);
	check(starter != nullptr, "newGame builds the starter floor");
	check(Dungeon::hero != nullptr, "newGame installs the hero");
	const uint32_t starterMapHash =
		Dungeon::level != nullptr ? hashMap(*Dungeon::level) : 0;
	const int starterWidth =
		Dungeon::level != nullptr ? Dungeon::level->width() : 0;
	const int starterHeight =
		Dungeon::level != nullptr ? Dungeon::level->height() : 0;
	const int starterRooms =
		starter != nullptr ? starter->rooms().size() : -1;
	const int heroPos = Dungeon::hero != nullptr ? Dungeon::hero->pos : -1;

	// The game loop stamps Game.realTime every frame; a headless test drives
	// no loop, so set it before saveAll() reads it for lastPlayed.
	Game::realTime = 123456789;

	Dungeon::saveAll();

	check(watabou::utils::FileUtils::fileExists(
	          GamesInProgress::gameFile(1)),
	      "saveAll wrote game1/game.dat");
	check(watabou::utils::FileUtils::fileExists(
	          GamesInProgress::depthFile(1, 1, 0)),
	      "saveAll wrote game1/depth1.dat");
	check(GamesInProgress::gameExists(1), "gameExists sees the slot");

	// ---------------------------------- 2: the slot metadata in the file
	GamesInProgress::slotStates.clear();
	const spd::Ref<GamesInProgress::Info> info =
		GamesInProgress::check(1);
	check(info != nullptr, "check() reads the slot back");
	if (info != nullptr) {
		checkEq(info->slot, 1, "slot");
		checkEq(info->depth, 1, "depth");
		checkEq(info->challenges, 0, "challenges");
		checkEq(info->version, Level::GAME_VERSION_CODE, "version");
		checkEq(info->seed, 0x39C0DE, "seed");
		check(info->heroClass.has_value() &&
		          *info->heroClass == HeroClass::WARRIOR,
		      "hero class");
		checkEq(info->level, Dungeon::hero->lvl, "hero level");
		checkEq(info->hp, Dungeon::hero->HP, "hero HP");
		checkEq(info->ht, Dungeon::hero->HT, "hero HT");
		check(info->lastPlayed > 0, "lastPlayed was stamped");
	}
	// checkAll() reads every slot and sorts by level.
	const spd::ArrayList<spd::Ref<GamesInProgress::Info>> all =
		GamesInProgress::checkAll();
	checkEq(all.size(), 1, "checkAll lists the one saved slot");
	if (all.size() == 1) {
		checkEq(all.get(0)->slot, 1, "checkAll's slot");
	}

	// ------------------------------- 3: hero + level round-trip through Bundle
	Dungeon::resetRun();
	check(Dungeon::hero == nullptr, "resetRun drops the hero");
	check(Dungeon::level == nullptr, "resetRun drops the level");
	Dungeon::depth = -1;

	Dungeon::loadGame(1);
	check(Dungeon::hero != nullptr, "loadGame restores the hero");
	checkEq(Dungeon::depth, 1, "loadGame restores the depth");
	checkEq(Dungeon::seed, 0x39C0DE, "loadGame restores the seed");
	check(Dungeon::hero != nullptr &&
	          Dungeon::hero->heroClass == HeroClass::WARRIOR,
	      "loadGame restores the hero class");
	check(Dungeon::hero != nullptr && Dungeon::hero->pos == heroPos,
	      "loadGame restores the hero position");

	const spd::Ref<Level> loadedLevel = Dungeon::loadLevel(1);
	check(loadedLevel != nullptr, "loadLevel restores the level");
	if (loadedLevel != nullptr) {
		checkEq(loadedLevel->width(), starterWidth, "restored width");
		checkEq(loadedLevel->height(), starterHeight, "restored height");
		checkEq(static_cast<long long>(hashMap(*loadedLevel)),
		        static_cast<long long>(starterMapHash), "restored map");
		check(std::strcmp(loadedLevel->javaClassName(),
		                  Dungeon::levelClassName(1, 0)) == 0,
		      "restored the level as the real depth-1 class");
		const levels::RegularLevel* regular = loadedLevel->asRegularLevel();
		check(regular != nullptr, "restored level is a RegularLevel");
		if (regular != nullptr) {
			checkEq(regular->rooms().size(), starterRooms,
			        "restored room count");
		}
	}

	// ------------------------------------- 4: one InterlevelScene descend
	// Re-enter the depth-1 run and pre-generate depth 2 on disk.
	Dungeon::resetRun();
	GamesInProgress::slotStates.clear();
	GamesInProgress::selectedClass = HeroClass::WARRIOR;
	Dungeon::seed = 0x39C0DE;
	Dungeon::depth = 1;
	Dungeon::branch = 0;
	spd::Ref<levels::RegularLevel> starter2 =
		Dungeon::newGame(HeroClass::WARRIOR);
	check(starter2 != nullptr, "second run builds its starter floor");
	checkEq(starter2 != nullptr ? starter2->rooms().size() : -1,
	        starterRooms, "the same seed rebuilds the same room count");

	// The depth-2 level as if the player had already been there.
	const spd::Ref<levels::SewerLevel> fakeLevel = makeFakeLevel();
	const uint32_t fakeMapHash = hashMap(*fakeLevel);
	Dungeon::depth = 2;
	Dungeon::level = fakeLevel;
	Dungeon::saveLevel(1);
	Dungeon::depth = 1;
	Dungeon::level = starter2;
	Dungeon::generatedLevels.add(2);  // levelId(2, 0)

	// The transition the scene follows from depth 1 to depth 2.
	Dungeon::level->transitions.add(
		spd::makeRef<features::LevelTransition>(
			*Dungeon::level, Dungeon::level->entrance(),
			features::LevelTransition::Type::REGULAR_EXIT));
	{
		const auto& t = Dungeon::level->transitions.get(0);
		t->destDepth = 2;
		t->destBranch = 0;
		t->destType = features::LevelTransition::Type::REGULAR_EXIT;
	}
	scenes::InterlevelScene::mode = scenes::InterlevelScene::Mode::DESCEND;
	scenes::InterlevelScene::curTransition =
		Dungeon::level->transitions.get(0);

	Game game(&scenes::InterlevelScene::createScene, 480, 320);
	game.create();
	game.setFrameDelta(0.2f);
	game.render();  // create(): the synchronous loading runs descend()

	checkEq(Dungeon::depth, 2, "descend moved the run to depth 2");
	check(Dungeon::level != nullptr &&
	          std::strcmp(Dungeon::level->javaClassName(),
	                      Dungeon::levelClassName(2, 0)) == 0,
	      "descend loaded a level of the depth-2 class");
	check(Dungeon::level != nullptr &&
	          hashMap(*Dungeon::level) == fakeMapHash,
	      "descend loaded the pre-generated depth-2 map");
	check(Dungeon::hero != nullptr && Dungeon::hero->pos == 40,
	      "switchLevel placed the hero on the exit transition");

	game.destroy();
	Dungeon::resetRun();

	// ------------------------------------------- 5: Rankings file round-trip
	Rankings::INSTANCE.unload();
	{
		auto rec = spd::makeRef<Rankings::Record>();
		rec->win = true;
		rec->score = 4321;
		rec->heroClass = HeroClass::MAGE;
		rec->armorTier = 2;
		rec->herolevel = 7;
		rec->depth = 12;
		rec->customSeed = spd::String("");
		rec->gameID = spd::String("wave39-test-id");
		Rankings::INSTANCE.records.add(rec);
		Rankings::INSTANCE.lastRecord = 0;
		Rankings::INSTANCE.totalNumber = 1;
		Rankings::INSTANCE.wonNumber = 1;
	}
	Rankings::INSTANCE.save();
	check(watabou::utils::FileUtils::fileExists(
	          spd::String(Rankings::RANKINGS_FILE)),
	      "Rankings::save wrote rankings.dat");

	Rankings::INSTANCE.unload();
	checkEq(Rankings::INSTANCE.records.size(), 0, "unload drops the records");
	Rankings::INSTANCE.load();
	checkEq(Rankings::INSTANCE.records.size(), 1, "load restores the record");
	if (Rankings::INSTANCE.records.size() == 1) {
		const spd::Ref<Rankings::Record>& rec =
			Rankings::INSTANCE.records.get(0);
		check(rec->win, "record win");
		checkEq(rec->score, 4321, "record score");
		check(rec->heroClass.has_value() &&
		          *rec->heroClass == HeroClass::MAGE,
		      "record hero class");
		checkEq(rec->herolevel, 7, "record hero level");
		checkEq(rec->depth, 12, "record depth");
		check(rec->gameID == spd::String("wave39-test-id"), "record game id");
	}
	Rankings::INSTANCE.unload();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures,
		             g_checks);
		return 1;
	}
	std::printf("wave39_save_load: all %d checks passed\n", g_checks);
	return 0;
}
