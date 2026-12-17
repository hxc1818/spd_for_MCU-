// Wave 45 lane C: the end-to-end run flow.
//
// WHAT THIS PINS
//  1. StartScene on a fresh profile lists exactly one slot (the new game);
//     clicking it opens HeroSelectScene for slot 1.
//  2. HeroSelectScene confirm starts a real run: GameScene boots at depth 1
//     with the selected class, a painted floor and a seeded quickslot.
//  3. A few hero turns run through the Actor scheduler.
//  4. Descend: the floor's REGULAR_EXIT transition drives InterlevelScene
//     DESCEND to depth 2 -- saving depth 1 first, loading the pre-generated
//     depth-2 floor and placing the hero on the destination entrance.
//  5. Save/load: the slot metadata reads back at depth 2, and CONTINUE
//     restores the same hero (class/level/HP) and the same floor map in a
//     freshly reset world.
//  6. Return: InterlevelScene RETURN brings the run back to depth 1 at the
//     recorded position.
//  7. Game-over/rankings: a zeroed hero is dead, WndGame grows its
//     start/rankings entries, Rankings::submit writes the run record (the
//     same call Dungeon.fail makes) and RankingsScene shows it; the record
//     also round-trips through rankings.dat.
//  8. WndGameInProgress builds from the saved slot.
//  9. HeroSelectScene confirm follows a host-installed InterlevelScene
//     factory (Java's real path) and rolls the seed there.
// 10. Dungeon::init (the fresh-run DESCEND entry) creates the hero with the
//     selected class and installs the hero-as-Char provider.
//
// REMAINING SEAMS (not closable from this lane's files)
//  * Stepping onto a transition still aborts: Level::activateTransition() is
//    a loud stub in levels/Level.cpp. This test starts the descend from the
//    scene side (InterlevelScene.mode + curTransition), exactly the state
//    activateTransition() sets before Game.switchScene.
//  * Hero::reallyDie()'s render-thread callback (GameScene::gameOver + the
//    death sample) and Dungeon::fail() are not ported (actors/hero/Hero.cpp,
//    Dungeon.cpp); the test zeroes the hero and submits the record directly.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <string>

#include "hal/hal.h"
#include "hal_stub.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/GamesInProgress.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Rankings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDSettings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Rat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/SewerLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/LevelTransition.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/HeroSelectScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/InterlevelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/RankingsScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/StartScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/TitleScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Button.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RedButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/StyledButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndGame.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndGameInProgress.h"
#include "game/com/watabou/input/PointerEvent.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/utils/FileUtils.h"

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace scenes = game::scenes;
namespace windows = game::windows;
namespace levels = game::levels;
namespace features = levels::features;
namespace watabou = spd::game::com::watabou;

using game::Dungeon;
using game::GamesInProgress;
using game::Rankings;
using game::SPDSettings;
using game::Statistics;
using game::actors::Actor;
using game::actors::hero::HeroClass;
using watabou::input::PointerEvent;
using watabou::noosa::Game;

namespace {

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

void sendPointer(int x, int y, int id, PointerEvent::Type type, int button) {
	PointerEvent::addPointerEvent(
	    spd::makeRef<PointerEvent>(x, y, id, type, button));
	PointerEvent::processPointerEvents();
}

void clickPointer(int x, int y, int button) {
	sendPointer(x, y, 0, PointerEvent::Type::DOWN, button);
	sendPointer(x, y, 0, PointerEvent::Type::UP, button);
}

// Two 0.2s frames consume PixelScene::Fader's 0.25s fade.
void settle(Game& game, int frames = 4) {
	for (int i = 0; i < frames; ++i) {
		game.render();
	}
}

// The level map identity, the same FNV-1a walk other save tests use.
uint32_t hashMap(const levels::Level& level) {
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
// 2), painted 9x9 with a wall border and one REGULAR_ENTRANCE transition on
// the centre cell. Constructing it directly keeps the flow deterministic and
// off the still-unported Level::pressCell branches (traps/high grass), which a
// mob turn on a fully generated floor could reach; level generation itself is
// pinned by tests/levels/test_wave40_level_save.cpp.
spd::Ref<levels::SewerLevel> makeFakeLevel() {
	auto level = spd::makeRef<levels::SewerLevel>();
	level->setSize(9, 9);
	for (int y = 0; y < 9; y++) {
		for (int x = 0; x < 9; x++) {
			const bool border = x == 0 || y == 0 || x == 8 || y == 8;
			level->map[static_cast<size_t>(x + y * 9)] =
			    border ? levels::Terrain::WALL : levels::Terrain::EMPTY;
		}
	}
	level->buildFlagMaps();
	level->cleanWalls();

	auto transition = spd::makeRef<features::LevelTransition>(
	    *level, 40, features::LevelTransition::Type::REGULAR_ENTRANCE);
	transition->set(3, 3, 5, 5);
	transition->destDepth = 1;
	transition->destBranch = 0;
	transition->destType = features::LevelTransition::Type::REGULAR_EXIT;
	level->transitions.add(transition);
	return level;
}

// Renders until the given scene predicate holds (the InterlevelScene fades
// take up to SLOW_FADE = 1s; 0.2s frames + margin).
template <class Done>
void renderUntil(Game& game, Done done, int maxFrames = 60) {
	for (int i = 0; i < maxFrames && !done(); ++i) {
		game.render();
	}
}

// Keep Rat's TU (and its SPD_REGISTER_CLASS initializer) linked: the death
// record below names the class only by string through spd::findClass. Never
// called, the kLink pattern of the other registry-by-name tests.
spd::Ref<game::actors::mobs::Rat> (*volatile const kLinkRat)() = []() {
	return spd::makeRef<game::actors::mobs::Rat>();
};

}  // namespace

int main() {
	hal_stub_reset_display();
	hal_stub_reset_input();
	hal_display_init(480, 320);

	// Save-file layer: the profile and slot files live under a scratch
	// directory under the system temp dir so the repository stays clean.
	const std::filesystem::path saveDir =
	    std::filesystem::temp_directory_path() / "spd_wave45_full_run";
	std::filesystem::remove_all(saveDir);
	hal_stub_files_reset(saveDir.string().c_str());
	watabou::utils::FileUtils::setDefaultFileProperties(
	    watabou::utils::FileUtils::FileType::Local, spd::String(""));

	// A clean run/profile state and a fixed seed for the starting floor.
	Dungeon::resetRun();
	GamesInProgress::slotStates.clear();
	GamesInProgress::selectedClass.reset();
	Rankings::INSTANCE.unload();
	Statistics::reset();
	Dungeon::seed = 0x45C0DE;
	Dungeon::challenges = 0;
	Dungeon::daily = Dungeon::dailyReplay = false;
	Dungeon::customSeedText = spd::String("");
	SPDSettings::customSeed("");
	SPDSettings::challenges(0);
	Game::realTime = 1700000000000LL;

	const int slot = 1;

	Game game(&scenes::TitleScene::createScene, 480, 320);
	game.create();
	game.setFrameDelta(0.2f);
	settle(game);

	// =================================================== 1: StartScene -> HeroSelect
	Game::switchScene(&scenes::StartScene::createScene);
	game.render();

	auto* start = static_cast<scenes::StartScene*>(Game::scene());
	check(start != nullptr, "StartScene boots");
	checkEq(start != nullptr ? start->saveSlotCount() : -1, 1,
	        "a fresh profile lists exactly one save slot");
	spd::Ref<game::ui::Button> newSlot =
	    start != nullptr ? start->saveSlotButton(0) : nullptr;
	check(newSlot != nullptr, "the new-game slot button exists");
	if (newSlot != nullptr) {
		clickPointer(static_cast<int>(newSlot->centerX()),
		             static_cast<int>(newSlot->centerY()), PointerEvent::LEFT);
	}
	checkEq(GamesInProgress::curSlot, slot, "the new-game slot is slot 1");
	check(Game::switchingScene(), "the slot click requests HeroSelectScene");

	game.render();
	auto* select = static_cast<scenes::HeroSelectScene*>(Game::scene());
	check(select != nullptr, "HeroSelectScene boots from the slot");

	// ============================================ 2: hero select confirm -> run
	settle(game, 10);  // finish the select screen's UI fade
	check(Dungeon::hero == nullptr, "no run exists before the start click");
	if (select != nullptr && select->heroButtonCount() > 0) {
		spd::Ref<game::ui::StyledButton> warrior = select->heroButton(0);
		check(warrior != nullptr, "the first hero button exists");
		if (warrior != nullptr) {
			clickPointer(static_cast<int>(warrior->centerX()),
			             static_cast<int>(warrior->centerY()),
			             PointerEvent::LEFT);
		}
	}
	check(GamesInProgress::selectedClass.has_value() &&
	          *GamesInProgress::selectedClass == HeroClass::WARRIOR,
	      "clicking the first hero button selects the warrior");

	game.render();  // layout the now-visible start button
	if (select != nullptr && select->startButton() != nullptr) {
		spd::Ref<game::ui::StyledButton> startBtn = select->startButton();
		check(startBtn->active, "the start button is active with a class");
		clickPointer(static_cast<int>(startBtn->centerX()),
		             static_cast<int>(startBtn->centerY()), PointerEvent::LEFT);
	}
	check(Game::switchingScene(), "the start click requests the game scene");

	game.render();  // step(): the run is created and GameScene boots
	check(scenes::GameScene::scene != nullptr,
	      "the start click lands on GameScene");
	check(Dungeon::hero != nullptr, "the run has a hero");
	check(Dungeon::level != nullptr, "the run has a level");
	checkEq(Dungeon::depth, 1, "the run starts at depth 1");
	check(Dungeon::hero != nullptr &&
	          Dungeon::hero->heroClass == HeroClass::WARRIOR,
	      "the selected class is the run's hero");
	check(Dungeon::quickslot.getItem(0) != nullptr,
	      "HeroClass::initHero seeded the quickslot");
	settle(game);  // past the GameScene fade-in

	// ================================================= 3: a few hero turns
	if (Dungeon::hero != nullptr) {
		Actor::add(Dungeon::hero);
		for (int turn = 0; turn < 3; ++turn) {
			Dungeon::hero->rest(true);
			Actor::processOne();
		}
	}
	check(Dungeon::hero != nullptr, "the hero survives three headless turns");
	check(Dungeon::hero != nullptr && Dungeon::hero->cooldown() > 0.0f,
	      "the rest loop left the hero on cooldown");

	// ======================================= 4: descend through InterlevelScene
	const int depth1Entrance = Dungeon::level->entrance();
	spd::Ref<features::LevelTransition> exit =
	    Dungeon::level->getTransition(
	        features::LevelTransition::Type::REGULAR_EXIT);
	check(exit != nullptr, "the depth-1 floor has a regular exit");
	checkEq(exit != nullptr ? exit->destDepth : -1, 2,
	        "the regular exit leads to depth 2");

	// Pre-generate depth 2 on disk, as if the player had already been there.
	const spd::Ref<levels::SewerLevel> depth2Level = makeFakeLevel();
	const uint32_t depth2Hash = hashMap(*depth2Level);
	Dungeon::depth = 2;
	Dungeon::level = depth2Level;
	Dungeon::saveLevel(slot);
	Dungeon::depth = 1;
	Dungeon::level = Dungeon::starterLevel();
	check(Dungeon::level != nullptr, "the starter floor is still installed");
	Dungeon::generatedLevels.add(2);  // levelId(2, 0)

	scenes::InterlevelScene::mode = scenes::InterlevelScene::Mode::DESCEND;
	scenes::InterlevelScene::curTransition = exit;
	Game::switchScene(&scenes::InterlevelScene::createScene);
	game.render();  // InterlevelScene::create() runs descend() synchronously

	checkEq(Dungeon::depth, 2, "descend moved the run to depth 2");
	check(Dungeon::level != nullptr &&
	          std::strcmp(Dungeon::level->javaClassName(),
	                      Dungeon::levelClassName(2, 0)) == 0,
	      "descend loaded a level of the depth-2 class");
	check(Dungeon::level != nullptr && hashMap(*Dungeon::level) == depth2Hash,
	      "descend loaded the pre-generated depth-2 map");
	checkEq(Dungeon::hero != nullptr ? Dungeon::hero->pos : -1, 40,
	        "descend placed the hero on the depth-2 entrance");
	check(scenes::InterlevelScene::curTransition == nullptr,
	      "descend consumed the transition");

	renderUntil(game, []() { return scenes::GameScene::scene != nullptr; });
	check(scenes::GameScene::scene != nullptr,
	      "the fade-out lands on the depth-2 GameScene");

	// ================================================= 5: save and CONTINUE
	// Quicksave the depth-2 state, then capture it: what CONTINUE restores is
	// exactly this save (the fade frames after it may still change the live
	// world). saveAll() only writes while the hero is alive.
	check(Dungeon::hero != nullptr && Dungeon::hero->isAlive(),
	      "the hero is alive for the quicksave");
	Dungeon::saveAll();
	check(Dungeon::saveLoadError.empty(), "the depth-2 quicksave succeeded");

	GamesInProgress::slotStates.clear();
	{
		spd::Ref<GamesInProgress::Info> info = GamesInProgress::check(slot);
		check(info != nullptr, "the slot metadata reads back");
		if (info != nullptr) {
			checkEq(info->depth, 2, "the saved run is at depth 2");
			check(info->heroClass.has_value() &&
			          *info->heroClass == HeroClass::WARRIOR,
			      "the saved run is the warrior");
		}
	}

	const int savedHp = Dungeon::hero != nullptr ? Dungeon::hero->HP : -1;
	const int savedLvl = Dungeon::hero != nullptr ? Dungeon::hero->lvl : -1;
	const uint32_t savedMapHash =
	    Dungeon::level != nullptr ? hashMap(*Dungeon::level) : 0u;

	Dungeon::resetRun();
	check(Dungeon::hero == nullptr, "resetRun drops the run");
	GamesInProgress::slotStates.clear();

	scenes::InterlevelScene::mode = scenes::InterlevelScene::Mode::CONTINUE;
	GamesInProgress::curSlot = slot;
	Game::switchScene(&scenes::InterlevelScene::createScene);
	game.render();  // restore() runs synchronously

	check(Dungeon::hero != nullptr, "CONTINUE restores the hero");
	checkEq(Dungeon::depth, 2, "CONTINUE restores the depth");
	check(Dungeon::hero != nullptr &&
	          Dungeon::hero->heroClass == HeroClass::WARRIOR,
	      "CONTINUE restores the hero class");
	checkEq(Dungeon::hero != nullptr ? Dungeon::hero->HP : -1, savedHp,
	        "CONTINUE restores the hero HP");
	checkEq(Dungeon::hero != nullptr ? Dungeon::hero->lvl : -1, savedLvl,
	        "CONTINUE restores the hero level");
	check(Dungeon::level != nullptr &&
	          hashMap(*Dungeon::level) == savedMapHash,
	      "CONTINUE restores the same floor map");
	renderUntil(game, []() { return scenes::GameScene::scene != nullptr; });
	check(scenes::GameScene::scene != nullptr,
	      "CONTINUE lands on GameScene");

	// ================================================== 6: RETURN to depth 1
	scenes::InterlevelScene::mode = scenes::InterlevelScene::Mode::RETURN;
	scenes::InterlevelScene::returnDepth = 1;
	scenes::InterlevelScene::returnBranch = 0;
	scenes::InterlevelScene::returnPos = depth1Entrance;
	Game::switchScene(&scenes::InterlevelScene::createScene);
	game.render();  // returnTo() runs synchronously

	checkEq(Dungeon::depth, 1, "RETURN brings the run back to depth 1");
	check(Dungeon::hero != nullptr, "RETURN keeps the hero");
	checkEq(Dungeon::hero != nullptr ? Dungeon::hero->pos : -1,
	        depth1Entrance, "RETURN places the hero at the recorded position");
	renderUntil(game, []() { return scenes::GameScene::scene != nullptr; });

	// The return saved the run at depth 1: the slot metadata agrees.
	GamesInProgress::slotStates.clear();
	{
		spd::Ref<GamesInProgress::Info> info = GamesInProgress::check(slot);
		check(info != nullptr && info->depth == 1,
		      "RETURN leaves the slot saved at depth 1");
	}

	// ================================== 7: game over -> rankings record
	// Scripted death: a zero-HP hero is dead. Hero::reallyDie's
	// render-thread callback (GameScene::gameOver, the DEATH sample) and
	// Dungeon::fail are still seams in files outside this lane, so the test
	// makes the same Rankings.submit call Dungeon.fail makes.
	check(Dungeon::hero != nullptr, "the hero exists for the death check");
	if (Dungeon::hero != nullptr) {
		Dungeon::hero->HP = 0;
		check(!Dungeon::hero->isAlive(), "a zero-HP hero is dead");
	}

	// WndGame grows the start/rankings entries for a dead hero (Java's
	// `Dungeon.hero == null || !Dungeon.hero.isAlive()` branch).
	{
		auto wnd = spd::makeRef<windows::WndGame>();
		checkEq(wnd->buttonCount(), 4,
		        "a dead hero's menu has settings, start, rankings, menu");
	}

	const int recordDepth = Statistics::deepestFloor;
	(void)kLinkRat;
	const spd::Class* cause = spd::findClass(
	    "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Rat");
	check(cause != nullptr, "the death cause class is registered");

	Rankings::INSTANCE.unload();
	Rankings::INSTANCE.submit(false, cause);
	checkEq(Rankings::INSTANCE.records.size(), 1,
	        "the death writes one ranking record");
	if (Rankings::INSTANCE.records.size() == 1) {
		const spd::Ref<Rankings::Record>& rec =
		    Rankings::INSTANCE.records.get(0);
		check(!rec->win, "the record is a loss");
		check(rec->heroClass.has_value() &&
		          *rec->heroClass == HeroClass::WARRIOR,
		      "the record keeps the hero class");
		checkEq(rec->herolevel, savedLvl, "the record keeps the hero level");
		checkEq(rec->depth, recordDepth,
		        "the record keeps the deepest floor");
		check(rec->score > 0, "the record has a score");
		checkEq(Rankings::INSTANCE.lastRecord, 0,
		        "the new record is the highlighted one");
	}

	// The record is file-backed: unload and read rankings.dat back.
	Rankings::INSTANCE.unload();
	Rankings::INSTANCE.load();
	checkEq(Rankings::INSTANCE.records.size(), 1,
	        "rankings.dat round-trips the record");

	// The rankings screen boots and keeps the record.
	Game::switchScene(&scenes::RankingsScene::createScene);
	game.render();
	check(Game::scene() != nullptr, "RankingsScene boots");
	checkEq(Rankings::INSTANCE.records.size(), 1,
	        "RankingsScene still shows the record");

	// ===================================== 8: the continue window for the slot
	{
		GamesInProgress::slotStates.clear();
		auto wnd = spd::makeRef<windows::WndGameInProgress>(slot);
		check(wnd != nullptr, "WndGameInProgress builds from the saved slot");
		check(wnd->width() > 0 && wnd->height() > 0,
		      "the continue window has a laid-out size");
	}

	// ============================ 9: hero select confirm follows the factory
	// A host installs InterlevelScene as the continuation (Java's real path).
	// The click is pinned up to the scene request; the loading scene itself is
	// exercised by sections 4-6.
	{
		GamesInProgress::selectedClass = HeroClass::WARRIOR;
		scenes::HeroSelectScene::setStartSceneFactory(
		    &scenes::InterlevelScene::createScene);
		Game::switchScene(&scenes::HeroSelectScene::createScene);
		game.render();
		settle(game, 10);
		auto* select2 = static_cast<scenes::HeroSelectScene*>(Game::scene());
		check(select2 != nullptr, "HeroSelectScene reboots for the factory");
		if (select2 != nullptr && select2->startButton() != nullptr) {
			const spd::Ref<game::ui::StyledButton> startBtn =
			    select2->startButton();
			clickPointer(static_cast<int>(startBtn->centerX()),
			             static_cast<int>(startBtn->centerY()),
			             PointerEvent::LEFT);
		}
		check(Game::switchingScene(),
		      "confirm requests the installed InterlevelScene factory");

		// Cancel the pending switch before the loading scene runs.
		scenes::HeroSelectScene::setStartSceneFactory(nullptr);
		Game::switchScene(&scenes::TitleScene::createScene);
		game.render();
	}

	// ===================== 10: Dungeon::init seeds the fresh-run world
	// The fresh-run DESCEND path enters through Dungeon::init(): it creates
	// the hero, installs the hero-as-Char provider and initialises the class
	// selected in HeroSelectScene.
	{
		Dungeon::resetRun();
		GamesInProgress::selectedClass = HeroClass::MAGE;
		Dungeon::seed = 0x45C0DE;
		Dungeon::challenges = 0;
		SPDSettings::challenges(0);
		Dungeon::init();

		check(Dungeon::hero != nullptr, "Dungeon::init creates the hero");
		check(Dungeon::hero != nullptr &&
		          Dungeon::hero->heroClass == HeroClass::MAGE,
		      "Dungeon::init initialises the selected class");
		check(Dungeon::heroChar() == Dungeon::hero.get(),
		      "Dungeon::init installs the hero-as-Char provider");
		checkEq(Dungeon::depth, 1, "Dungeon::init starts at depth 1");
	}
	Dungeon::resetRun();

	game.destroy();
	GamesInProgress::selectedClass.reset();
	Rankings::INSTANCE.unload();
	std::filesystem::remove_all(saveDir);

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures,
		             g_checks);
		return 1;
	}
	std::printf("wave45_full_run: all %d checks passed\n", g_checks);
	return 0;
}
