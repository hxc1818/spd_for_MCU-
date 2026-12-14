// Tests for the TitleScene port.
//
// WHAT THIS PINS
//  1. Boot inside a headless Game with TitleScene::createScene() as the
//     factory: after the fade the PLAY/ABOUT buttons and the title text exist
//     and the RGB565 framebuffer contains drawn pixels.
//  2. Clicking ABOUT at its screen centre opens exactly one Window child;
//     HAL_ACT_BACK closes it again (the Window consumes the key).
//  3. Clicking PLAY without a wired factory opens a modal Window instead of
//     doing nothing; BACK closes that one too.
//  4. With a dummy factory installed, clicking PLAY requests a scene switch
//     and the next Game::render() lands on the dummy scene. The static seam
//     is reset to null afterwards.

#include <cstdio>

#include "hal/hal.h"
#include "hal_stub.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/TitleScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"
#include "game/com/watabou/input/KeyEvent.h"
#include "game/com/watabou/input/PointerEvent.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Gizmo.h"
#include "game/com/watabou/noosa/Renderer.h"
#include "game/com/watabou/noosa/Scene.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::TitleScene;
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

spd::Ref<Scene> g_dummyScene;

spd::Ref<Scene> dummyFactory() {
	g_dummyScene = spd::makeRef<Scene>();
	return g_dummyScene;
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

}  // namespace

int main() {
	hal_stub_reset_display();
	hal_stub_reset_input();
	hal_display_init(480, 320);

	Game game(&TitleScene::createScene, 480, 320);
	game.create();
	game.setFrameDelta(0.2f);
	game.render();  // first frame: Camera.reset() + TitleScene::create()

	TitleScene* titleScene = static_cast<TitleScene*>(Game::scene());
	check(titleScene != nullptr, "TitleScene::createScene built the scene");
	if (titleScene == nullptr) {
		std::fprintf(stderr, "TitleScene was not created\n");
		return 1;
	}

	// Two 0.2s frames consume Fader::FADE_TIME (0.25s); the third draws the
	// scene without the fade overlay.
	game.render();
	game.render();

	// ------------------------------------------------- 1: shell contents
	check(titleScene->playButton() != nullptr, "PLAY button exists");
	check(titleScene->aboutButton() != nullptr, "ABOUT button exists");
	check(titleScene->titleText() != nullptr, "title text exists");

	if (titleScene->playButton()) {
		check(titleScene->playButton()->text() == "PLAY",
		      "PLAY button carries its label");
	}
	if (titleScene->aboutButton()) {
		check(titleScene->aboutButton()->text() == "ABOUT",
		      "ABOUT button carries its label");
	}
	if (titleScene->titleText()) {
		check(titleScene->titleText()->text() == "SHATTERED PIXEL DUNGEON",
		      "title text carries the game name");
	}

	Renderer* renderer = Game::renderer();
	check(renderer != nullptr, "headless renderer exists");
	if (renderer != nullptr) {
		check(renderer->pixelAt(0, 0) != 0,
		      "background is drawn at the top-left");
		check(renderer->pixelAt(479, 319) != 0,
		      "background covers the bottom-right");
		if (titleScene->playButton()) {
			const int px =
			    static_cast<int>(titleScene->playButton()->centerX());
			const int py =
			    static_cast<int>(titleScene->playButton()->centerY());
			check(renderer->pixelAt(px, py) != 0,
			      "PLAY button is drawn at its centre");
		}
	}

	// ------------------------------------------------ 2: ABOUT modal
	auto about = titleScene->aboutButton();
	check(about != nullptr, "ABOUT button available for the click");
	if (about) {
		clickPointer(static_cast<int>(about->centerX()),
		             static_cast<int>(about->centerY()), PointerEvent::LEFT);
		checkEq(windowCount(titleScene), 1, "clicking ABOUT opens one Window");

		sendKey(HAL_ACT_BACK, true);
		checkEq(windowCount(titleScene), 0,
		        "BACK closes the ABOUT Window");
	}

	// ------------------------------------- 3: PLAY fallback modal
	auto play = titleScene->playButton();
	check(play != nullptr, "PLAY button available for the click");
	if (play) {
		clickPointer(static_cast<int>(play->centerX()),
		             static_cast<int>(play->centerY()), PointerEvent::LEFT);
		checkEq(windowCount(titleScene), 1,
		        "PLAY without a factory opens the no-game Window");

		sendKey(HAL_ACT_BACK, true);
		checkEq(windowCount(titleScene), 0,
		        "BACK closes the no-game Window");
	}

	// ------------------------------------------- 4: wired scene switch
	TitleScene::setPlaySceneFactory(&dummyFactory);
	check(TitleScene::playSceneFactory() == &dummyFactory,
	      "setPlaySceneFactory stores the factory");

	if (play) {
		clickPointer(static_cast<int>(play->centerX()),
		             static_cast<int>(play->centerY()), PointerEvent::LEFT);
		check(Game::switchingScene(), "PLAY requests a scene switch");

		game.render();
		check(g_dummyScene != nullptr, "the dummy factory ran");
		check(Game::scene() == g_dummyScene.get(),
		      "PLAY switches to the wired scene");
	}

	TitleScene::setPlaySceneFactory(nullptr);
	check(TitleScene::playSceneFactory() == nullptr,
	      "the factory seam resets to null");

	game.destroy();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("title_scene: all %d checks passed\n", g_checks);
	return 0;
}
