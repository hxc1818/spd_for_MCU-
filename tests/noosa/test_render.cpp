// Rendering tests pinned through the headless HAL stub.
//
// A golden image would need a display-independent reference we do not have;
// instead this pins the OBSERVABLE draw sequence:
//  * what the framebuffer contains after a frame (which member won an overlap
//    => draw order),
//  * how many band commits a present produced and in which band the last one
//    ended (the HAL commit contract),
//  * that hidden members are skipped, that camera scroll/zoom move the quad,
//  * that frame() + flipHorizontal sample the right texel,
//  * that tint/alpha go through the lighting + blend path.

#include <cstdio>

#include "hal/hal.h"
#include "hal_stub.h"

#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/ColorBlock.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/MovieClip.h"
#include "game/com/watabou/noosa/Scene.h"
#include "game/com/watabou/noosa/Texture.h"

using namespace spd::game::com::watabou;
using noosa::Bitmap;
using noosa::Camera;
using noosa::ColorBlock;
using noosa::Game;
using noosa::Image;
using noosa::Scene;
using noosa::Texture;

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
		std::fprintf(stderr, "FAIL: %s (got 0x%04X, want 0x%04X)\n",
		             what, static_cast<unsigned>(got), static_cast<unsigned>(want));
		++g_failures;
	}
}

uint16_t fbAt(int x, int y) {
	return hal_stub_fb()[y * HAL_DISPLAY_W + x];
}

class RenderScene : public Scene {
public:
	spd::Ref<ColorBlock> red;
	spd::Ref<ColorBlock> green;
	spd::Ref<Image> quad;

	void create() override {
		Scene::create();

		red = spd::makeRef<ColorBlock>(4, 4, static_cast<int>(0xFFFF0000u));
		red->x = 10;
		red->y = 10;
		add(red);

		green = spd::makeRef<ColorBlock>(4, 4, static_cast<int>(0xFF00FF00u));
		green->x = 12;
		green->y = 12;
		add(green);

		// 2x1 texture: texel 0 red, texel 1 blue.
		auto bmp = spd::makeRef<Bitmap>(2, 1);
		bmp->set(0, 0, 0xFFFF0000u);
		bmp->set(1, 0, 0xFF0000FFu);
		auto tex = spd::makeRef<Texture>(bmp);
		quad = spd::makeRef<Image>(tex);
		quad->frame(0, 0, 2, 1);
		quad->x = 100;
		quad->y = 50;
		add(quad);
	}
};

spd::Ref<RenderScene> g_scene;

spd::Ref<Scene> sceneFactory() {
	g_scene = spd::makeRef<RenderScene>();
	return g_scene;
}

}  // namespace

int main() {
	hal_stub_reset_display();
	hal_stub_reset_input();
	int rc = hal_display_init(HAL_DISPLAY_W, HAL_DISPLAY_H);
	check(rc == HAL_OK, "display init");
	if (rc != HAL_OK) return 1;

	Game game(sceneFactory, HAL_DISPLAY_W, HAL_DISPLAY_H);
	game.create();

	// Frame 1: no scene yet -> draw does nothing, then the scene is created.
	game.render();
	check(g_scene != nullptr, "scene created on the first frame");
	checkEq(hal_stub_commit_count(), 8, "one present = height/band_height commits");
	{
		int y0 = -2, y1 = -2;
		hal_stub_last_band(&y0, &y1);
		checkEq(y0, 280, "last band starts at 280");
		checkEq(y1, 320, "last band ends at 320");
	}
	checkEq(fbAt(10, 10), 0, "first frame drew nothing (draw precedes scene switch)");

	// Frame 2: the scene draws, then updates.
	game.render();
	checkEq(fbAt(10, 10), 0xF800, "red block drawn at (10,10)");
	checkEq(fbAt(11, 11), 0xF800, "red block covers its 4x4 area");
	checkEq(fbAt(12, 12), 0x07E0, "green (added later) wins the overlap");
	checkEq(fbAt(14, 14), 0x07E0, "green block drawn at (14,14)");
	checkEq(fbAt(16, 16), 0, "outside the blocks is background");

	// Texture frame: left texel red, right texel blue.
	checkEq(fbAt(100, 50), 0xF800, "quad texel 0 is red");
	checkEq(fbAt(101, 50), 0x001F, "quad texel 1 is blue");

	// Flip samples the other way.
	g_scene->quad->flipHorizontal = true;
	game.render();
	checkEq(fbAt(100, 50), 0x001F, "flipped quad samples texel 1 first");
	g_scene->quad->flipHorizontal = false;

	// Hidden members are skipped.
	g_scene->green->visible = false;
	game.render();
	checkEq(fbAt(14, 14), 0, "hidden member is not drawn");
	g_scene->green->visible = true;

	// Camera scroll and zoom move the quad on screen.
	Camera::main->scroll.set(5, 5);
	game.render();
	checkEq(fbAt(95, 45), 0xF800, "scroll shifts the quad by -5");

	Camera::main->zoom = 2.0f;
	game.render();
	checkEq(fbAt(190, 90), 0xF800, "zoom 2 doubles the screen position");
	Camera::main->zoom = 1.0f;
	Camera::main->scroll.set(0, 0);

	// Tint: force the quad to pure green; every covered pixel is green.
	g_scene->quad->tint(0x00FF00, 1.0f);
	game.render();
	checkEq(fbAt(100, 50), 0x07E0, "tint replaces the texture colour");
	g_scene->quad->resetColor();

	// Alpha 0.5 over the black background: half red, quantised to RGB565.
	g_scene->quad->alpha(0.5f);
	game.render();
	checkEq(fbAt(100, 50), 0x8000, "50% alpha blends with the background");
	g_scene->quad->resetColor();

	// Draw order is member order: bringToFront swaps the overlap winner.
	g_scene->bringToFront(g_scene->red.get());
	game.render();
	checkEq(fbAt(12, 12), 0xF800, "bringToFront moves red over green");

	// MovieClip (the "Actor" alias): advancing elapsed time advances frames.
	{
		auto bmp = spd::makeRef<Bitmap>(2, 1);
		bmp->set(0, 0, 0xFFFF0000u);
		bmp->set(1, 0, 0xFF0000FFu);
		auto tex = spd::makeRef<Texture>(bmp);
		auto clip = spd::makeRef<noosa::MovieClip>(tex);
		auto anim = spd::makeRef<noosa::MovieClip::Animation>(10, true);  // 0.1s
		anim->setFrames({spd::game::com::watabou::utils::RectF(0, 0, 0.5f, 1),
		                 spd::game::com::watabou::utils::RectF(0.5f, 0, 1, 1)});
		clip->play(anim);
		check(clip->frame().left == 0.0f, "movieclip starts on frame 0");
		Game::elapsed = 0.15f;
		clip->update();
		check(clip->frame().left == 0.5f, "movieclip advances after delay");
	}

	game.destroy();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("render: all %d checks passed\n", g_checks);
	return 0;
}
