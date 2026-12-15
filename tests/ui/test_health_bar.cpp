// Tests for the SPD ui HealthBar port.
//
// WHAT THIS PINS
//  1. Construction builds the four ColorBlocks in Java order with Java's exact
//     ARGB colours and sets the component height to 2.
//  2. level(health, shield, DOT) lays each block out as a fraction of the bar
//     width, rounds UP to the nearest pixel, and pins the DOT block to the end
//     of the shield block (never wider than it).
//  3. level(value) zeroes shield and DOT; layout honours the camera zoom.
//  4. level(Char*) divides HP/shield/DOT by max(HP + shield, HT), and a null
//     Char changes nothing.
//  5. A headless frame paints the dark-red background and the green HP fill,
//     with the HP fill drawn on top of the background.

#include <cstdio>

#include "hal/hal.h"
#include "hal_stub.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/HealthBar.h"
#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/ColorBlock.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Scene.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::Char;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::PixelScene;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::HealthBar;
using spd::game::com::watabou::noosa::Camera;
using spd::game::com::watabou::noosa::ColorBlock;
using spd::game::com::watabou::noosa::Game;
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

void checkNear(float got, float want, const char* what) {
	++g_checks;
	const float diff = got - want;
	const float dist = diff < 0.0f ? -diff : diff;
	if (dist > 1e-4f) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what,
		             static_cast<double>(got), static_cast<double>(want));
		++g_failures;
	}
}

class ProbeHealthBar : public HealthBar {
public:
	ColorBlock* bgBlock() const { return bg.get(); }
	ColorBlock* shieldBlock() const { return shld.get(); }
	ColorBlock* hpBlock() const { return hp.get(); }
	ColorBlock* dotBlock() const { return dot.get(); }
};

// A concrete Char for the level(Char*) overload.
class TestChar : public Char {
public:
	bool act() override { return false; }
	const char* javaClassName() const override {
		return "com.spdtest.HealthBarChar";
	}
};

class BarScene : public Scene {
public:
	spd::Ref<ProbeHealthBar> bar;

	void create() override {
		Scene::create();
		bar = spd::makeRef<ProbeHealthBar>();
		bar->setRect(10.0f, 10.0f, 100.0f, 2.0f);
		bar->level(0.5f);
		add(bar);
	}
};

spd::Ref<BarScene> g_scene;

spd::Ref<Scene> sceneFactory() {
	g_scene = spd::makeRef<BarScene>();
	return g_scene;
}

uint16_t fbAt(int x, int y) {
	return hal_stub_fb()[y * HAL_DISPLAY_W + x];
}

}  // namespace

int main() {
	// ------------------------------------------- 1: construction / colours
	auto bar = spd::makeRef<ProbeHealthBar>();

	checkNear(bar->height(), 2.0f, "the bar is two pixels tall");
	check(bar->bgBlock() != nullptr, "the background block exists");
	check(bar->shieldBlock() != nullptr, "the shield block exists");
	check(bar->hpBlock() != nullptr, "the HP block exists");
	check(bar->dotBlock() != nullptr, "the DOT block exists");
	if (!bar->bgBlock() || !bar->shieldBlock() || !bar->hpBlock() ||
	    !bar->dotBlock()) {
		return 1;
	}

	check(bar->bgBlock()->texture->bitmap().get(0, 0) == 0xFFAA0000u,
	      "background is 0xFFAA0000");
	check(bar->shieldBlock()->texture->bitmap().get(0, 0) == 0xFFFFFFFFu,
	      "shield is 0xFFFFFFFF");
	check(bar->hpBlock()->texture->bitmap().get(0, 0) == 0xFF00EE00u,
	      "HP is 0xFF00EE00");
	check(bar->dotBlock()->texture->bitmap().get(0, 0) == 0x66000000u,
	      "DOT is 0x66000000");

	// ------------------------------------------------- 2: fraction layout
	bar->setRect(0.0f, 0.0f, 100.0f, 2.0f);
	bar->level(0.5f, 0.75f, 0.1f);

	checkNear(bar->bgBlock()->widthScaled(), 100.0f, "background is full width");
	checkNear(bar->hpBlock()->widthScaled(), 50.0f, "HP is half the width");
	checkNear(bar->shieldBlock()->widthScaled(), 75.0f, "shield is 75%");
	checkNear(bar->dotBlock()->widthScaled(), 10.0f, "DOT is 10%");
	checkNear(bar->dotBlock()->x, 65.0f,
	          "DOT is pinned to the end of the shield");

	// The DOT block is clamped to the shield block.
	bar->level(0.5f, 0.75f, 0.9f);
	checkNear(bar->dotBlock()->widthScaled(), 75.0f,
	          "DOT cannot be wider than the shield");
	checkNear(bar->dotBlock()->x, 0.0f, "a clamped DOT sits at the bar start");

	// Rounding is up to the next pixel.
	bar->level(0.501f);
	checkNear(bar->hpBlock()->widthScaled(), 51.0f, "0.501 rounds up to 51 px");
	checkNear(bar->shieldBlock()->widthScaled(), 0.0f,
	          "level(value) clears the shield");
	checkNear(bar->dotBlock()->widthScaled(), 0.0f,
	          "level(value) clears the DOT");

	// A camera zoom changes the pixel grid the rounding happens on.
	auto cam = spd::makeRef<Camera>(0, 0, 100, 100, 2.0f);
	bar->camera_ = cam.get();
	bar->setRect(0.0f, 0.0f, 100.0f, 2.0f);
	bar->level(0.333f, 0.667f, 0.111f);
	checkNear(bar->hpBlock()->widthScaled(), 33.5f,
	          "zoom 2 rounds HP on a half-pixel grid");
	checkNear(bar->shieldBlock()->widthScaled(), 67.0f, "zoom 2 shield width");
	checkNear(bar->dotBlock()->widthScaled(), 11.5f, "zoom 2 DOT width");
	checkNear(bar->dotBlock()->x, 55.5f, "zoom 2 DOT position");
	bar->camera_ = nullptr;

	// ---------------------------------------------------- 3: level(Char*)
	auto ch = spd::makeRef<TestChar>();
	ch->HT = 100;
	ch->HP = 50;

	bar->setRect(0.0f, 0.0f, 100.0f, 2.0f);
	bar->level(ch.get());
	checkNear(bar->hpBlock()->widthScaled(), 50.0f, "Char HP 50/100");
	checkNear(bar->shieldBlock()->widthScaled(), 50.0f, "Char shield 0/100");

	ch->HP = 150;  // max(HP, HT) so over-heal fills the bar
	bar->level(ch.get());
	checkNear(bar->hpBlock()->widthScaled(), 100.0f, "over-heal clamps to 100%");
	checkNear(bar->shieldBlock()->widthScaled(), 100.0f,
	          "over-heal fills the shield too");

	ch->HP = 40;
	bar->level(ch.get());
	checkNear(bar->hpBlock()->widthScaled(), 40.0f, "Char HP 40/100");

	const float before = bar->hpBlock()->widthScaled();
	bar->level(static_cast<Char*>(nullptr));
	checkNear(bar->hpBlock()->widthScaled(), before,
	          "a null Char changes nothing");

	// ------------------------------------------------------- 4: rendering
	hal_stub_reset_display();
	hal_stub_reset_input();
	const int rc = hal_display_init(480, 320);
	check(rc == HAL_OK, "display init");
	if (rc != HAL_OK) return 1;

	Game game(sceneFactory, 480, 320);
	game.create();
	game.render();  // first frame creates the scene
	check(g_scene != nullptr, "scene created on the first frame");
	if (!g_scene) {
		game.destroy();
		return 1;
	}

	game.render();  // draw the bar: HP covers x = 10..59

	const uint16_t hpPixel = fbAt(12, 10);
	const uint16_t bgPixel = fbAt(80, 10);
	check(hpPixel != 0, "the HP fill is painted");
	check(bgPixel != 0, "the background is painted");
	check(hpPixel != bgPixel, "HP and background colours differ");

	g_scene->bar->level(1.0f);
	game.render();
	check(fbAt(80, 10) == fbAt(12, 10),
	      "a full HP bar paints green over the whole background");

	game.destroy();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("health_bar: all %d checks passed\n", g_checks);
	return 0;
}
