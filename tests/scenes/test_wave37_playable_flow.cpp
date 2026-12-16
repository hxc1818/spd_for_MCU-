// Wave 37 end-to-end headless playable loop.
//
// WHAT THIS PINS
//  1. TitleScene boots in a headless Game (the pinned PLAY/ABOUT surface).
//  2. TitleScene -> StartScene -> HeroSelectScene all boot as real scenes.
//  3. HeroSelectScene with a selected class starts a run: Dungeon::newGame()
//     installs the hero and a depth-1 level, and the start button lands on a
//     live GameScene (the real HUD + scene lifecycle).
//  4. A hero turn runs through the Actor scheduler and parks again.
//  5. The GameScene window helpers open and close WndBag, WndGame and
//     WndSettings through the modal lifecycle.
//
// No SDL, no real audio, deterministic: the stub HAL and a fixed seed.
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdio>

#include "hal/hal.h"
#include "hal_stub.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/GamesInProgress.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/HeroSelectScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/StartScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/TitleScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/StyledButton.h"
#include "game/com/watabou/input/KeyEvent.h"
#include "game/com/watabou/input/PointerEvent.h"
#include "game/com/watabou/noosa/Game.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Dungeon;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::GamesInProgress;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::Actor;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::hero::Hero;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::hero::HeroClass;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::Level;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::GameScene;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::HeroSelectScene;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::StartScene;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::TitleScene;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::StyledButton;
using spd::game::com::watabou::input::KeyEvent;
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

void sendKey(int code, bool pressed) {
	KeyEvent::addKeyEvent(code, pressed);
	KeyEvent::processKeyEvents();
}

// Two 0.2s frames consume PixelScene::Fader's 0.25s fade.
void settle(Game& game, int frames = 4) {
	for (int i = 0; i < frames; ++i) {
		game.render();
	}
}

}  // namespace

int main() {
	hal_stub_reset_display();
	hal_stub_reset_input();
	hal_display_init(480, 320);

	Dungeon::resetRun();
	Dungeon::seed = 0x37CEED;
	GamesInProgress::selectedClass.reset();

	Game game(&TitleScene::createScene, 480, 320);
	game.create();
	game.setFrameDelta(0.2f);
	settle(game);

	// ------------------------------------------------ 1: title scene
	TitleScene* title = static_cast<TitleScene*>(Game::scene());
	check(title != nullptr, "TitleScene boots");
	if (title != nullptr) {
		check(title->playButton() != nullptr, "TitleScene has PLAY");
		check(title->aboutButton() != nullptr, "TitleScene has ABOUT");
		check(title->titleText() != nullptr, "TitleScene has the title text");
	}

	// ------------------------------- 2: title -> start -> hero select
	Game::switchScene(&StartScene::createScene);
	game.render();
	StartScene* start = static_cast<StartScene*>(Game::scene());
	check(start != nullptr, "StartScene boots from the title path");

	Game::switchScene(&HeroSelectScene::createScene);
	game.render();
	HeroSelectScene* select = static_cast<HeroSelectScene*>(Game::scene());
	check(select != nullptr, "HeroSelectScene boots from the start path");

	// --------------------------- 3: hero select starts a real run
	settle(game, 10);  // finish the select screen's UI fade-in
	check(Dungeon::hero == nullptr, "no run exists before the start click");
	if (select != nullptr && select->heroButtonCount() > 0) {
		spd::Ref<StyledButton> warrior = select->heroButton(0);
		check(warrior != nullptr, "the first hero button exists");
		if (warrior != nullptr) {
			clickPointer(static_cast<int>(warrior->centerX()),
			             static_cast<int>(warrior->centerY()),
			             PointerEvent::LEFT);
			check(GamesInProgress::selectedClass.has_value(),
			      "clicking a hero selects a class");
			check(GamesInProgress::selectedClass.has_value() &&
			          *GamesInProgress::selectedClass == HeroClass::WARRIOR,
			      "the first hero button is the warrior");

			game.render();  // layout the now-visible start button
			StyledButton* startBtn = select->startButton().get();
			check(startBtn != nullptr, "the start button exists");
			check(startBtn != nullptr && startBtn->active,
			      "the start button is active with a class");

			if (startBtn != nullptr) {
				clickPointer(static_cast<int>(startBtn->centerX()),
				             static_cast<int>(startBtn->centerY()),
				             PointerEvent::LEFT);
				check(Game::switchingScene(),
				      "the start click requests the game scene");

				game.render();  // step(): the HeroSelect factory runs
				check(GameScene::scene != nullptr,
				      "the start click lands on GameScene");
				check(Dungeon::hero != nullptr, "the run has a hero");
				check(Dungeon::level != nullptr, "the run has a level");
				checkEq(Dungeon::depth, 1, "the run starts at depth 1");
				if (Dungeon::hero != nullptr) {
					check(Dungeon::hero->heroClass == HeroClass::WARRIOR,
					      "the selected class is the run's hero");
				}
			}
		}
	}
	settle(game);  // past the GameScene fade-in

	// ------------------------------------------- 4: one hero turn
	if (Dungeon::hero != nullptr) {
		// A full rest is a complete turn: Hero::act spends TIME_TO_REST and
		// schedules the next one without touching the unported observe path.
		Dungeon::hero->rest(true);
		const bool ran = Actor::processOne();
		check(ran, "the scheduler processed the hero's turn");
		check(!Actor::processing(), "the turn finished and parked the hero");
	}

	// ------------------------------------- 5: bag / game / settings windows
	GameScene::openBagWindow();
	check(GameScene::showingWindow(), "the bag window opens");
	sendKey(HAL_ACT_BACK, true);
	check(!GameScene::showingWindow(), "BACK closes the bag window");

	GameScene::openGameWindow();
	check(GameScene::showingWindow(), "the game menu opens");
	sendKey(HAL_ACT_BACK, true);
	check(!GameScene::showingWindow(), "BACK closes the game menu");

	GameScene::openSettingsWindow();
	check(GameScene::showingWindow(), "the settings window opens");
	sendKey(HAL_ACT_BACK, true);
	check(!GameScene::showingWindow(), "BACK closes the settings window");

	game.destroy();
	Dungeon::resetRun();
	GamesInProgress::selectedClass.reset();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave37_playable_flow: all %d checks passed\n", g_checks);
	return 0;
}
