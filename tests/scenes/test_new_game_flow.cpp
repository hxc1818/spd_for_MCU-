// Tests for the playable new-game flow (Dungeon::newGame + TitleScene PLAY).
//
// WHAT THIS PINS
//  1. Dungeon::newGame() installs a hero and a depth-1 RegularLevel, puts the
//     hero on the entrance cell and seeds the quickslot through
//     HeroClass::initHero().
//  2. Re-entering a run (newGame again) releases the previous hero and level
//     and rebuilds the same floor from the same seed: no leak, no crash.
//  3. TitleScene PLAY, wired by GameMain::wireDefaultScenes(), lands on a
//     populated GameScene.
//  4. GameMain::resetDemoState() drops the run and the factory seams.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <memory>

#include "hal/hal.h"
#include "hal_stub.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/GameMain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/RegularLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/TitleScene.h"
#include "game/com/watabou/input/PointerEvent.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Scene.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Dungeon;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::GameMain;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::hero::
	Hero;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::hero::
	HeroClass;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::Level;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::
	RegularLevel;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::Terrain;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::GameScene;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::TitleScene;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::RedButton;
using spd::game::com::watabou::input::PointerEvent;
using spd::game::com::watabou::noosa::Game;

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

}  // namespace

int main() {
	hal_stub_reset_display();
	hal_stub_reset_input();
	hal_display_init(480, 320);

	// ------------------------------------------- 1: headless new-game entry
	Dungeon::resetRun();
	check(Dungeon::hero == nullptr, "resetRun clears the hero");
	check(Dungeon::level == nullptr, "resetRun clears the level");
	check(Dungeon::starterLevel() == nullptr,
	      "resetRun clears the starter level");
	checkEq(Dungeon::depth, 0, "resetRun clears the depth");

	Dungeon::seed = 0x5EED;

	uint32_t firstMapHash = 0;
	{
		const spd::Ref<RegularLevel> starter =
			Dungeon::newGame(HeroClass::WARRIOR);

		check(starter != nullptr, "newGame builds a starter level");
		check(Dungeon::hero != nullptr, "newGame installs Dungeon::hero");
		check(Dungeon::level != nullptr, "newGame installs Dungeon::level");
		checkEq(Dungeon::depth, 1, "the new game starts at depth 1");
		checkEq(Dungeon::branch, 0, "the new game starts at branch 0");
		check(Dungeon::levelHasBeenGenerated(1, 0),
		      "the starter floor counts as generated (newLevel bookkeeping)");

		check(Dungeon::starterLevel() != nullptr,
		      "the starter level is inspectable as a RegularLevel");
		if (Dungeon::starterLevel() != nullptr) {
			check(static_cast<Level*>(Dungeon::starterLevel().get()) ==
			          Dungeon::level.get(),
			      "Dungeon::level is the starter RegularLevel");
			check(!Dungeon::starterLevel()->rooms().isEmpty(),
			      "the starter level has painted rooms");
			checkEq(Dungeon::starterLevel()->width() > 0 ? 1 : 0, 1,
			        "the starter level has a width");
			checkEq(Dungeon::starterLevel()->height() > 0 ? 1 : 0, 1,
			        "the starter level has a height");
		}

		check(Dungeon::hero->pos == Dungeon::level->entrance(),
		      "the hero stands on the entrance cell");
		check(Dungeon::level->insideMap(Dungeon::hero->pos),
		      "the hero cell is inside the map");
		check(Dungeon::level->passable[
		          static_cast<size_t>(Dungeon::hero->pos)] != 0,
		      "the hero cell is passable");
		checkEq(Dungeon::level->map[
		            static_cast<size_t>(Dungeon::hero->pos)],
		        Terrain::ENTRANCE, "the hero cell is the ENTRANCE terrain");
		check(Dungeon::hero->heroClass == HeroClass::WARRIOR,
		      "the hero has the requested class");
		check(Dungeon::quickslot.getItem(0) != nullptr,
		      "HeroClass::initHero seeded the quickslot");
		check(Dungeon::heroChar() == Dungeon::hero.get(),
		      "Dungeon::heroChar() resolves to the new hero");

		firstMapHash = hashMap(*Dungeon::level);
	}

	// ------------------------- 2: re-entering releases the old run and
	//                              rebuilds it deterministically
	std::weak_ptr<Level> oldLevel;
	std::weak_ptr<Hero> oldHero;
	{
		const spd::Ref<RegularLevel> first = Dungeon::newGame(HeroClass::MAGE);
		check(first != nullptr, "the second newGame builds a level");
		oldLevel = first;
		oldHero = Dungeon::hero;
		check(Dungeon::hero->heroClass == HeroClass::MAGE,
		      "re-entry installs the new hero class");
	}

	const spd::Ref<RegularLevel> second = Dungeon::newGame(HeroClass::ROGUE);
	check(second != nullptr, "the third newGame builds a level");
	check(oldLevel.expired(), "re-entry releases the previous level");
	check(oldHero.expired(), "re-entry releases the previous hero");
	checkEq(Dungeon::depth, 1, "re-entry keeps depth 1");
	check(Dungeon::hero != nullptr && Dungeon::level != nullptr,
	      "re-entry keeps hero and level installed");
	check(Dungeon::hero->heroClass == HeroClass::ROGUE,
	      "re-entry keeps the latest hero class");
	check(Dungeon::hero->pos == Dungeon::level->entrance(),
	      "re-entry places the hero on the entrance cell");
	checkEq(hashMap(*Dungeon::level), firstMapHash,
	        "the same seed rebuilds the same starter map");

	// --------------------------------- 3: TitleScene PLAY starts a run
	GameMain::wireDefaultScenes();
	check(TitleScene::playSceneFactory() ==
	          &GameMain::startPlayableDemoScene,
	      "wireDefaultScenes installs the new-game PLAY factory");
	check(GameScene::fallbackSceneFactory() == &TitleScene::createScene,
	      "wireDefaultScenes installs the title fallback");

	Dungeon::resetRun();
	{
		Game game(&TitleScene::createScene, 480, 320);
		game.create();
		game.setFrameDelta(0.2f);
		// First frame creates the scene; the next ones consume the fade.
		game.render();
		game.render();
		game.render();
		game.render();

		TitleScene* title = static_cast<TitleScene*>(Game::scene());
		check(title != nullptr, "TitleScene is the active scene");
		check(Dungeon::hero == nullptr, "no run exists before PLAY");

		if (title != nullptr && title->playButton() != nullptr) {
			const spd::Ref<RedButton> play = title->playButton();
			clickPointer(static_cast<int>(play->centerX()),
			             static_cast<int>(play->centerY()),
			             PointerEvent::LEFT);
			check(Game::switchingScene(), "PLAY requests the game scene");

			game.render();  // step(): the factory runs and GameScene boots

			check(GameScene::scene != nullptr,
			      "PLAY lands on an active GameScene");
			check(Dungeon::hero != nullptr,
			      "PLAY started the new game (hero)");
			check(Dungeon::level != nullptr,
			      "PLAY started the new game (level)");
			checkEq(Dungeon::depth, 1, "PLAY starts at depth 1");
			check(Dungeon::starterLevel() != nullptr,
			      "PLAY built the starter RegularLevel");

			// Draw past the fade-in GameScene::create() starts.
			for (int frame = 0; frame < 4; ++frame) {
				game.render();
			}
		}

		game.destroy();
	}

	// ---------------------------------------------------- 4: clean teardown
	GameMain::resetDemoState();
	check(Dungeon::hero == nullptr, "reset clears Dungeon::hero");
	check(Dungeon::level == nullptr, "reset clears Dungeon::level");
	check(Dungeon::starterLevel() == nullptr,
	      "reset clears the starter level");
	checkEq(Dungeon::depth, 0, "reset clears Dungeon::depth");
	check(TitleScene::playSceneFactory() == nullptr,
	      "reset clears the play factory");
	check(GameScene::fallbackSceneFactory() == nullptr,
	      "reset clears the fallback factory");

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures,
		             g_checks);
		return 1;
	}
	std::printf("new_game_flow: all %d checks passed\n", g_checks);
	return 0;
}
