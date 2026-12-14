// Tests for the SPD ui Window port.
//
// WHAT THIS PINS
//  1. Construction inside a headless Game/PixelScene: isWindow() recognises a
//     Window (and not a scene), width()/height() report the requested size and
//     the private camera is centred with the chrome's dimensions.
//  2. resize() re-centres and re-sizes the camera; offset()/getOffset() move it;
//     boundOffsetWithMargin() clamps both a too-large and a too-negative
//     offset back inside the screen margin.
//  3. The full-screen blocker closes the window only when the click lands
//     outside the chrome: inside is ignored, outside calls onBackPressed() ->
//     hide() (removed from the scene, exists == false).
//  4. A pressed HAL back key closes a second Window and is consumed, so the
//     scene's own back handler never runs.
//  5. A headless Renderer draw paints the chrome inside the centred window
//     region and leaves the area outside it clear.

#include <cstdio>

#include "hal/hal.h"
#include "hal_stub.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"
#include "game/com/watabou/input/KeyEvent.h"
#include "game/com/watabou/input/PointerEvent.h"
#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/NinePatch.h"
#include "game/com/watabou/noosa/Renderer.h"
#include "game/com/watabou/noosa/Scene.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::PixelScene;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::Window;
using spd::game::com::watabou::input::KeyEvent;
using spd::game::com::watabou::input::PointerEvent;
using spd::game::com::watabou::noosa::Camera;
using spd::game::com::watabou::noosa::Game;
using spd::game::com::watabou::noosa::NinePatch;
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

spd::Ref<PixelScene> g_scene;

spd::Ref<Scene> sceneFactory() {
	g_scene = spd::makeRef<PixelScene>();
	return g_scene;
}

// Exposes the protected pieces the test inspects and counts back presses.
class ProbeWindow : public Window {
public:
	ProbeWindow(int w, int h) : Window(w, h) {}

	int backPressed = 0;

	NinePatch* chromePatch() const { return chrome.get(); }

	void onBackPressed() override {
		++backPressed;
		Window::onBackPressed();
	}
};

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

}  // namespace

int main() {
	hal_stub_reset_display();
	hal_stub_reset_input();
	hal_display_init(480, 320);

	Game game(sceneFactory, 480, 320);
	game.create();
	game.setFrameDelta(1.0f / 60.0f);
	game.render();  // first frame: Camera.reset() + the scene is created

	check(g_scene != nullptr, "scene factory ran");
	check(PixelScene::uiCamera != nullptr, "uiCamera exists");
	check(PixelScene::defaultZoom == 1.0f, "480x320 uses zoom 1");

	// ------------------------------------------------ 1: construction
	auto wnd = spd::makeRef<ProbeWindow>(100, 60);
	g_scene->add(wnd);

	check(Window::isWindow(wnd.get()), "a Window is recognised by isWindow");
	check(!Window::isWindow(g_scene.get()), "a scene is not a Window");
	checkEq(wnd->width(), 100, "width() reports the requested width");
	checkEq(wnd->height(), 60, "height() reports the requested height");

	Camera* cam = wnd->camera();
	check(cam != nullptr, "the window has its own camera");
	if (cam != nullptr) {
		checkEq(cam->width, 100 + wnd->chromePatch()->marginHor(),
		        "camera width is the chrome width");
		checkEq(cam->height, 60 + wnd->chromePatch()->marginVer(),
		        "camera height is the chrome height");
		checkEq(cam->x, (480 - cam->width) / 2, "camera centred on x");
		checkEq(cam->y, (320 - cam->height) / 2, "camera centred on y");
	}

	// ------------------------------------------- 2: resize / offset / bound
	wnd->resize(120, 80);
	checkEq(wnd->width(), 120, "resize updates width()");
	checkEq(wnd->height(), 80, "resize updates height()");

	cam = wnd->camera();
	check(cam != nullptr, "resize keeps the window camera");
	if (cam == nullptr) {
		game.destroy();
		return 1;
	}

	const int baseX = (480 - cam->width) / 2;
	const int baseY = (320 - cam->height) / 2;
	checkEq(cam->width, 120 + wnd->chromePatch()->marginHor(),
	        "resize re-sizes the camera to the chrome");
	checkEq(cam->height, 80 + wnd->chromePatch()->marginVer(),
	        "resize re-sizes the camera height");
	checkEq(cam->x, baseX, "resize re-centres x");
	checkEq(cam->y, baseY, "resize re-centres y");

	wnd->offset(15, -10);
	checkEq(wnd->getOffset().x, 15, "getOffset returns the x offset");
	checkEq(wnd->getOffset().y, -10, "getOffset returns the y offset");
	checkEq(cam->x, baseX + 15, "offset moves the camera on x");
	checkEq(cam->y, baseY - 10, "offset moves the camera on y");

	wnd->offset(1000, 1000);
	wnd->boundOffsetWithMargin(4);
	const int clampedX = (480 - 4) - baseX - cam->width;
	const int clampedY = (320 - 4) - baseY - cam->height;
	checkEq(wnd->getOffset().x, clampedX, "large x offset is clamped");
	checkEq(wnd->getOffset().y, clampedY, "large y offset is clamped");
	checkEq(cam->x + cam->width, 480 - 4, "clamped window touches the right margin");
	checkEq(cam->y + cam->height, 320 - 4, "clamped window touches the bottom margin");

	wnd->offset(-1000, -1000);
	wnd->boundOffsetWithMargin(4);
	checkEq(wnd->getOffset().x, 4 - baseX, "negative x offset is clamped");
	checkEq(wnd->getOffset().y, 4 - baseY, "negative y offset is clamped");
	checkEq(cam->x, 4, "clamped window touches the left margin");
	checkEq(cam->y, 4, "clamped window touches the top margin");

	wnd->offset(0, 0);
	checkEq(cam->x, baseX, "zero offset restores the centred x");
	checkEq(cam->y, baseY, "zero offset restores the centred y");

	// ------------------------------------- 3: blocker closes on outside click
	const int centreX = cam->x + cam->width / 2;
	const int centreY = cam->y + cam->height / 2;

	clickPointer(centreX, centreY, PointerEvent::LEFT);
	checkEq(wnd->backPressed, 0, "a click inside the chrome does not close");
	check(wnd->exists, "the window still exists after an inside click");
	check(wnd->parent == g_scene.get(), "the window is still attached");

	clickPointer(20, 20, PointerEvent::LEFT);
	checkEq(wnd->backPressed, 1, "a click outside the chrome calls onBackPressed");
	check(!wnd->exists, "hide() clears exists");
	check(wnd->parent == nullptr, "hide() detaches the window");
	checkEq(g_scene->indexOf(wnd.get()), -1, "hide() removes the window from the scene");

	// ------------------------------------------------ 4: back key handling
	auto wnd2 = spd::makeRef<ProbeWindow>(80, 40);
	g_scene->add(wnd2);

	sendKey(HAL_ACT_BACK, true);
	checkEq(wnd2->backPressed, 1, "the back key calls onBackPressed");
	check(!wnd2->exists, "the back key hides the window");
	checkEq(g_scene->indexOf(wnd2.get()), -1, "the back key removes it from the scene");
	check(!game.finished(), "the window consumed the back key");

	auto wnd3 = spd::makeRef<ProbeWindow>(40, 20);
	g_scene->add(wnd3);
	sendKey(HAL_ACT_BACK, false);
	check(wnd3->exists, "a back key release does not close the window");
	wnd3->hide();

	// ------------------------------------------------------- 5: drawing
	auto drawWnd = spd::makeRef<ProbeWindow>(100, 60);
	g_scene->add(drawWnd);

	game.render();

	Renderer* renderer = Game::renderer();
	Camera* drawCam = drawWnd->camera();
	check(renderer != nullptr, "the headless renderer exists");
	check(drawCam != nullptr, "the drawn window has a camera");
	if (renderer != nullptr && drawCam != nullptr) {
		const int cx = drawCam->x + drawCam->width / 2;
		const int cy = drawCam->y + drawCam->height / 2;
		check(renderer->pixelAt(cx, cy) != 0, "the chrome centre is painted");
		check(renderer->pixelAt(drawCam->x, drawCam->y) != 0,
		      "the chrome corner is painted");
		checkEq(renderer->pixelAt(drawCam->x - 8, drawCam->y - 8), 0,
		        "outside the window stays clear");
	}

	drawWnd->hide();

	game.destroy();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("window: all %d checks passed\n", g_checks);
	return 0;
}
