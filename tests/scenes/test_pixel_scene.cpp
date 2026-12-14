// Tests for the PixelScene port.
//
// WHAT THIS PINS
//  1. Boot: create() installs Camera.main and a separate uiCamera, picks the
//     landscape metrics for 480x320 and a default zoom of at least 1.
//  2. align() rounds to device pixels for a float, a Visual and a Component,
//     and uses the element's camera zoom once it has a camera.
//  3. renderTextBlock() returns a measured BitmapText.
//  4. fadeIn() adds a Fader that fades out and is killed after FADE_TIME;
//     switchNoFade suppresses exactly one fade in the next scene.
//  5. destroy() clears the shared uiCamera.

#include <cmath>
#include <cstdio>

#include "hal/hal.h"
#include "hal_stub.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/watabou/noosa/BitmapText.h"
#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Gizmo.h"
#include "game/com/watabou/noosa/Scene.h"
#include "game/com/watabou/noosa/Visual.h"
#include "game/com/watabou/noosa/ui/Component.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::PixelScene;
using spd::game::com::watabou::noosa::BitmapText;
using spd::game::com::watabou::noosa::Camera;
using spd::game::com::watabou::noosa::Game;
using spd::game::com::watabou::noosa::Gizmo;
using spd::game::com::watabou::noosa::Scene;
using spd::game::com::watabou::noosa::Visual;
using spd::game::com::watabou::noosa::ui::Component;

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

void checkNear(float got, float want, const char* what) {
	++g_checks;
	if (std::fabs(got - want) > 1e-4f) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what,
		             static_cast<double>(got), static_cast<double>(want));
		++g_failures;
	}
}

spd::Ref<PixelScene> g_scene;

spd::Ref<Scene> factory() {
	g_scene = spd::makeRef<PixelScene>();
	return g_scene;
}

}  // namespace

int main() {
	hal_stub_reset_display();
	hal_stub_reset_input();
	hal_display_init(480, 320);

	Game game(factory, 480, 320);
	game.create();
	game.setFrameDelta(1.0f / 60.0f);
	game.render();

	// ---------------------------------------------------------------- 1
	check(Camera::main != nullptr, "create() installs Camera.main");
	check(PixelScene::uiCamera != nullptr, "create() installs uiCamera");
	check(Camera::main != PixelScene::uiCamera,
	      "uiCamera is separate from Camera.main");
	check(PixelScene::landscape(), "480x320 is landscape");
	check(PixelScene::defaultZoom >= 1.0f, "defaultZoom >= 1");
	checkNear(PixelScene::defaultZoom, 1.0f, "480x320 fits at zoom 1");
	checkNear(PixelScene::minZoom, 1.0f, "minZoom = 1");
	checkNear(PixelScene::maxZoom, 2.0f, "maxZoom = 2 * defaultZoom");
	checkNear(PixelScene::uiCamera->zoom, PixelScene::defaultZoom,
	          "uiCamera uses defaultZoom");

	{
		const int savedW = Game::width;
		const int savedH = Game::height;
		Game::width = 320;
		Game::height = 480;
		check(!PixelScene::landscape(), "320x480 is portrait");
		Game::width = savedW;
		Game::height = savedH;
	}

	// ---------------------------------------------------------------- 2
	{
		const float saved = PixelScene::defaultZoom;
		PixelScene::defaultZoom = 4.0f;
		checkNear(PixelScene::align(1.1f), 1.0f,
		          "align(float) rounds down to 1/defaultZoom");
		checkNear(PixelScene::align(1.2f), 1.25f,
		          "align(float) rounds up to the next pixel");
		checkNear(PixelScene::align(nullptr, 1.2f), 1.25f,
		          "align(null camera, float) uses defaultZoom");
		PixelScene::defaultZoom = saved;
	}
	{
		auto cam = Camera::createFullscreen(2.0f);
		checkNear(PixelScene::align(cam.get(), 0.6f), 0.5f,
		          "align(camera, float) uses the camera zoom");
	}
	{
		const float saved = PixelScene::defaultZoom;
		PixelScene::defaultZoom = 2.0f;

		BitmapText text("A");
		text.x = 0.6f;
		text.y = 0.2f;
		PixelScene::align(&text);
		checkNear(text.x, 0.5f, "align(Visual) x with defaultZoom");
		checkNear(text.y, 0.0f, "align(Visual) y with defaultZoom");

		auto cam = Camera::createFullscreen(4.0f);
		text.camera_ = cam.get();
		text.x = 0.7f;
		text.y = 0.3f;
		PixelScene::align(&text);
		checkNear(text.x, 0.75f, "align(Visual) x with camera zoom");
		checkNear(text.y, 0.25f, "align(Visual) y with camera zoom");

		PixelScene::defaultZoom = saved;
	}
	{
		const float saved = PixelScene::defaultZoom;
		PixelScene::defaultZoom = 2.0f;

		Component component;
		component.setPos(0.7f, 0.3f);
		PixelScene::align(&component);
		checkNear(component.left(), 0.5f, "align(Component) left with defaultZoom");
		checkNear(component.top(), 0.5f, "align(Component) top with defaultZoom");

		auto cam = Camera::createFullscreen(4.0f);
		component.camera_ = cam.get();
		component.setPos(0.7f, 0.3f);
		PixelScene::align(&component);
		checkNear(component.left(), 0.75f, "align(Component) left with camera zoom");
		checkNear(component.top(), 0.25f, "align(Component) top with camera zoom");

		PixelScene::defaultZoom = saved;
	}

	// ---------------------------------------------------------------- 3
	{
		auto text = PixelScene::renderTextBlock("HELLO", 9);
		check(text != nullptr, "renderTextBlock returns a BitmapText");
		if (text) {
			check(text->width > 0.0f, "renderTextBlock measured width");
			check(text->height > 0.0f, "renderTextBlock measured height");
			checkNear(text->width, 29.0f, "HELLO is five 6px glyph cells wide");
			checkNear(text->scale.y, 9.0f / 7.0f,
			          "renderTextBlock applies the pixel size");
		}
	}

	// ---------------------------------------------------------------- 4
	check(!PixelScene::noFade, "noFade starts false");

	g_scene->fadeIn();
	checkEq(g_scene->length, 1, "fadeIn adds one child");
	spd::Ref<Gizmo> fader = g_scene->get(0);
	check(fader != nullptr, "the added child is a Fader");
	if (fader) {
		checkNear(static_cast<Visual*>(fader.get())->alpha(), 1.0f,
		          "Fader starts fully opaque");
	}

	game.setFrameDelta(0.2f);
	game.render();
	check(fader && fader->exists, "Fader survives a partial frame");
	game.render();
	check(fader && !fader->exists, "Fader is killed after FADE_TIME");
	if (fader) {
		checkNear(static_cast<Visual*>(fader.get())->alpha(), 0.0f,
		          "Fader ends fully transparent");
	}
	fader = nullptr;

	// switchNoFade: the requested scene consumes the flag on its first
	// fadeIn() and fades normally afterwards.
	PixelScene::switchNoFade(factory);
	check(PixelScene::noFade, "switchNoFade sets noFade");
	check(Game::switchingScene(), "switchNoFade requests a scene switch");
	game.render();
	check(!Game::switchingScene(), "the switch happens on the next frame");
	checkEq(g_scene->length, 0, "the new scene starts empty");

	g_scene->fadeIn();
	check(!PixelScene::noFade, "the first fadeIn consumes noFade");
	checkEq(g_scene->length, 0, "the consumed noFade suppresses the Fader");

	g_scene->fadeIn();
	checkEq(g_scene->length, 1, "the next fadeIn adds the Fader");

	// ---------------------------------------------------------------- 5
	g_scene->destroy();
	check(PixelScene::uiCamera == nullptr, "destroy() clears uiCamera");

	game.destroy();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("pixel_scene: all %d checks passed\n", g_checks);
	return 0;
}
