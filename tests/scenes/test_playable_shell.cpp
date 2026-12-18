// End-to-end test for the Playable Shell bootstrap (GameMain).
//
// WHAT THIS PINS
//  1. wireDefaultScenes() boots TitleScene and it paints RGB565 pixels.
//  2. Clicking ABOUT opens a modal Window; HAL_ACT_BACK closes it.
//  3. Clicking PLAY switches to GameScene with a demo Hero/Level and pixels.
//  4. GameScene modal helpers: show()/showingWindow(), BACK closes the Window.
//  5. BACK in GameScene: the MenuPane's BACK button opens WndGame first
//     (Java's listener order); with the menu hidden the scene fallback
//     returns to TitleScene.
//  6. spd_game_main() runs headless with --frames 3 and returns 0.
//  7. resetDemoState() clears the demo world and the factory seams.

#include <cstdio>

#include "hal/hal.h"
#include "hal_stub.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/GameMain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/TitleScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/MenuPane.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"
#include "game/com/watabou/input/KeyEvent.h"
#include "game/com/watabou/input/PointerEvent.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Gizmo.h"
#include "game/com/watabou/noosa/Renderer.h"
#include "game/com/watabou/noosa/Scene.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Dungeon;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::GameMain;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::GameScene;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::PixelScene;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::TitleScene;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::MenuPane;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::Window;
using spd::game::com::watabou::input::KeyEvent;
using spd::game::com::watabou::input::PointerEvent;
using spd::game::com::watabou::noosa::Game;
using spd::game::com::watabou::noosa::Gizmo;
using spd::game::com::watabou::noosa::Renderer;
using spd::game::com::watabou::noosa::Scene;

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

void checkEq(int got, int want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %d, want %d)\n", what, got, want);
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

int windowCount(const Scene* scene) {
	int count = 0;
	for (int i = 0; i < scene->length; ++i) {
		const spd::Ref<Gizmo> child = scene->get(i);
		if (child && Window::isWindow(child.get())) ++count;
	}
	return count;
}

bool anyPixelPainted(Renderer* renderer) {
	if (renderer == nullptr) return false;
	for (int y = 0; y < renderer->height(); ++y) {
		for (int x = 0; x < renderer->width(); ++x) {
			if (renderer->pixelAt(x, y) != 0) return true;
		}
	}
	return false;
}

}  // namespace

int main() {
	hal_stub_reset_display();
	hal_stub_reset_input();
	hal_display_init(480, 320);

	{
		// ------------------------------------- 1: wire + boot title
		GameMain::wireDefaultScenes();
		check(TitleScene::playSceneFactory() ==
		          &GameMain::startPlayableDemoScene,
		      "wireDefaultScenes installs the demo play factory");
		check(GameScene::fallbackSceneFactory() == &TitleScene::createScene,
		      "wireDefaultScenes installs the title fallback");

		Game game(&TitleScene::createScene, 480, 320);
		game.create();
		game.setFrameDelta(0.2f);
		// First frame creates the scene; two more consume the 0.25 s fade.
		game.render();
		game.render();
		game.render();
		game.render();

		TitleScene* titleScene = static_cast<TitleScene*>(Game::scene());
		check(titleScene != nullptr, "TitleScene is the active scene");
		if (titleScene == nullptr) {
			std::fprintf(stderr, "TitleScene was not created\n");
			return 1;
		}

		Renderer* renderer = Game::renderer();
		check(renderer != nullptr, "headless renderer exists");
		check(anyPixelPainted(renderer), "TitleScene paints RGB565 pixels");

		// ----------------------------------------- 2: ABOUT modal
		auto about = titleScene->aboutButton();
		check(about != nullptr, "ABOUT button exists");
		if (about) {
			clickPointer(static_cast<int>(about->centerX()),
			             static_cast<int>(about->centerY()),
			             PointerEvent::LEFT);
			checkEq(windowCount(titleScene), 1,
			        "clicking ABOUT opens one Window");

			sendKey(HAL_ACT_BACK, true);
			checkEq(windowCount(titleScene), 0,
			        "BACK closes the ABOUT Window");
		}

		// -------------------------------------- 3: PLAY -> GameScene
		auto play = titleScene->playButton();
		check(play != nullptr, "PLAY button exists");
		if (play) {
			clickPointer(static_cast<int>(play->centerX()),
			             static_cast<int>(play->centerY()),
			             PointerEvent::LEFT);
			check(Game::switchingScene(), "PLAY requests the demo scene");
		}

		game.render();  // step(): TitleScene -> GameScene
		check(GameScene::scene != nullptr, "PLAY switches to GameScene");
		check(PixelScene::inGameScene, "GameScene is the in-game scene");
		check(Dungeon::hero != nullptr, "the demo Hero exists");
		check(Dungeon::level != nullptr, "the demo Level exists");

		// Draw past the fade-in added by GameScene::create().
		for (int frame = 0; frame < 4; ++frame) {
			game.render();
		}
		check(anyPixelPainted(Game::renderer()),
		      "GameScene paints RGB565 pixels");

		// ------------------------------------- 4: GameScene modal
		GameScene::show(spd::makeRef<Window>(90, 50));
		check(GameScene::showingWindow(), "show() opens a Window");

		sendKey(HAL_ACT_BACK, true);
		check(!GameScene::showingWindow(), "BACK closes the Window");

		// ------------------------------------- 5: back to title
		// With the MenuPane present its BACK button is dispatched before the
		// scene's own listener (Java's order: KeyEvent is a stack-mode Signal
		// and the scene registered its listener first), so a bare BACK opens
		// WndGame instead of leaving the scene. The button fires onClick on
		// the release of a pressed key.
		check(!GameScene::showingWindow(), "no window before the menu BACK");
		sendKey(HAL_ACT_BACK, true);
		sendKey(HAL_ACT_BACK, false);
		check(GameScene::showingWindow(), "BACK opens WndGame from the menu");

		// WndGame's Window listener is newer than the menu's: BACK closes it.
		sendKey(HAL_ACT_BACK, true);
		check(!GameScene::showingWindow(), "BACK closes WndGame");

		// With the menu hidden the key reaches the scene again and asks for
		// the fallback TitleScene; while the menu is shown it always consumes
		// BACK first, exactly like Java.
		MenuPane* const menu = GameScene::scene != nullptr
		                           ? GameScene::scene->menuPane()
		                           : nullptr;
		check(menu != nullptr, "GameScene owns the MenuPane");
		if (menu != nullptr) menu->visible = false;
		sendKey(HAL_ACT_BACK, true);
		game.render();  // step(): GameScene -> TitleScene
		check(GameScene::scene == nullptr, "BACK leaves GameScene");
		check(!PixelScene::inGameScene, "BACK clears inGameScene");
	}

	// ------------------------------------- 6: C entry point
	char arg0[] = "spd_pc";
	char arg1[] = "--frames";
	char arg2[] = "3";
	char* argv[] = {arg0, arg1, arg2};
	checkEq(spd_game_main(3, argv), 0, "spd_game_main(--frames 3) returns 0");

	// ------------------------------------- 7: clean teardown
	GameMain::resetDemoState();
	check(Dungeon::hero == nullptr, "reset clears Dungeon::hero");
	check(Dungeon::level == nullptr, "reset clears Dungeon::level");
	checkEq(static_cast<int>(Dungeon::depth), 0, "reset clears Dungeon::depth");
	check(TitleScene::playSceneFactory() == nullptr,
	      "reset clears the play factory");
	check(GameScene::fallbackSceneFactory() == nullptr,
	      "reset clears the fallback factory");

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("playable_shell: all %d checks passed\n", g_checks);
	return 0;
}
