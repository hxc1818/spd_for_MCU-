// Tests for com.watabou.noosa.NinePatch.
//
// WHAT THIS PINS
//  1. Margin bookkeeping: the four margins, marginHor/marginVer, and the
//     derived inner rect (innerWidth/Height/Right/Bottom).
//  2. size() re-stretches the patch: Visual width/height and the inner rect
//     follow, while the natural size comes from the texture.
//  3. The sub-rect constructor keeps a 4x4 window of a 6x6 texture, and
//     texture() hands back the same shared texture.
//  4. The flip flags are readable through their getters.
//  5. Rendering: a 6x6 texture whose 3x3 regions are nine distinct colours,
//     with 2px margins, stretched to 20x16. Corners must stay 2x2 and keep
//     their colour, edges must stretch along one axis, the centre along both.
//     The flipped variants must mirror the source regions (and still cover
//     the same destination rects).

#include <cstdint>
#include <cstdio>

#include "hal/hal.h"
#include "hal_stub.h"

#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Color.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/NinePatch.h"
#include "game/com/watabou/noosa/Scene.h"
#include "game/com/watabou/noosa/Texture.h"

using namespace spd::game::com::watabou;
using noosa::Bitmap;
using noosa::Color;
using noosa::Game;
using noosa::NinePatch;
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

void checkEq(unsigned got, unsigned want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got 0x%04X, want 0x%04X)\n",
		             what, got, want);
		++g_failures;
	}
}

void checkEqF(float got, float want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %g, want %g)\n", what, got, want);
		++g_failures;
	}
}

uint16_t fbAt(int x, int y) {
	return hal_stub_fb()[y * HAL_DISPLAY_W + x];
}

void checkColor(int x, int y, uint32_t argb, const char* what) {
	checkEq(fbAt(x, y), Color::toRgb565(argb), what);
}

// Nine distinct region colours, row-major: [row][column].
constexpr uint32_t kTL = 0xFFFF0000u;  // red
constexpr uint32_t kT = 0xFFFF00FFu;   // magenta
constexpr uint32_t kTR = 0xFF00FF00u;  // green
constexpr uint32_t kL = 0xFFFF8000u;   // orange
constexpr uint32_t kC = 0xFFFFFFFFu;   // white
constexpr uint32_t kR = 0xFF8000FFu;   // purple
constexpr uint32_t kBL = 0xFF0000FFu;  // blue
constexpr uint32_t kB = 0xFF00FFFFu;   // cyan
constexpr uint32_t kBR = 0xFFFFFF00u;  // yellow

constexpr uint32_t kGrid[3][3] = {
    {kTL, kT, kTR},
    {kL, kC, kR},
    {kBL, kB, kBR},
};

void fillPatch(Bitmap& bmp) {
	for (int y = 0; y < 6; y++) {
		for (int x = 0; x < 6; x++) {
			bmp.set(x, y, kGrid[y / 2][x / 2]);
		}
	}
}

spd::Ref<Texture> makePatchTexture() {
	auto bmp = spd::makeRef<Bitmap>(6, 6);
	fillPatch(*bmp);
	return spd::makeRef<Texture>(bmp);
}

class PatchScene : public Scene {
public:
	spd::Ref<NinePatch> patch;

	void create() override {
		Scene::create();
		patch = spd::makeRef<NinePatch>(makePatchTexture(), 2);
		patch->size(20.0f, 16.0f);
		add(patch);
	}
};

spd::Ref<PatchScene> g_scene;

spd::Ref<Scene> sceneFactory() {
	g_scene = spd::makeRef<PatchScene>();
	return g_scene;
}

}  // namespace

int main() {
	// ------------------------------------------------- margins / inner rect
	const spd::Ref<Texture> tex = makePatchTexture();

	NinePatch all(tex, 2);
	checkEq(static_cast<unsigned>(all.marginLeft()), 2u, "marginLeft");
	checkEq(static_cast<unsigned>(all.marginRight()), 2u, "marginRight");
	checkEq(static_cast<unsigned>(all.marginTop()), 2u, "marginTop");
	checkEq(static_cast<unsigned>(all.marginBottom()), 2u, "marginBottom");
	checkEq(static_cast<unsigned>(all.marginHor()), 4u, "marginHor");
	checkEq(static_cast<unsigned>(all.marginVer()), 4u, "marginVer");

	checkEqF(all.width, 6.0f, "natural width comes from the texture");
	checkEqF(all.height, 6.0f, "natural height comes from the texture");
	checkEqF(all.innerWidth(), 2.0f, "innerWidth before stretching");
	checkEqF(all.innerHeight(), 2.0f, "innerHeight before stretching");
	checkEqF(all.innerRight(), 4.0f, "innerRight before stretching");
	checkEqF(all.innerBottom(), 4.0f, "innerBottom before stretching");

	// ------------------------------------------------------------- size()
	all.size(20.0f, 16.0f);
	checkEqF(all.width, 20.0f, "size() sets Visual width");
	checkEqF(all.height, 16.0f, "size() sets Visual height");
	checkEqF(all.innerWidth(), 16.0f, "innerWidth after stretching");
	checkEqF(all.innerHeight(), 12.0f, "innerHeight after stretching");
	checkEqF(all.innerRight(), 18.0f, "innerRight after stretching");
	checkEqF(all.innerBottom(), 14.0f, "innerBottom after stretching");

	// ------------------------------------------------- sub-rect constructor
	NinePatch sub(tex, 1, 1, 4, 4, 1);
	checkEqF(sub.width, 4.0f, "sub-rect width");
	checkEqF(sub.height, 4.0f, "sub-rect height");
	checkEqF(sub.innerWidth(), 2.0f, "sub-rect innerWidth");
	checkEqF(sub.innerHeight(), 2.0f, "sub-rect innerHeight");
	checkEqF(sub.innerRight(), 3.0f, "sub-rect innerRight");
	checkEqF(sub.innerBottom(), 3.0f, "sub-rect innerBottom");
	check(sub.texture() == tex, "texture() returns the shared texture");

	// Zero width/height means "the whole texture".
	NinePatch whole(tex, 1);
	checkEqF(whole.width, 6.0f, "zero width defaults to texture width");
	checkEqF(whole.height, 6.0f, "zero height defaults to texture height");

	// Asymmetric margins.
	NinePatch asym(tex, 1, 2, 3, 4);
	checkEq(static_cast<unsigned>(asym.marginHor()), 4u, "asymmetric marginHor");
	checkEq(static_cast<unsigned>(asym.marginVer()), 6u, "asymmetric marginVer");

	// ------------------------------------------------------------- flips
	check(!all.flipHorizontal(), "flipHorizontal defaults to false");
	all.flipHorizontal(true);
	check(all.flipHorizontal(), "flipHorizontal setter/getter");
	all.flipHorizontal(false);
	check(!all.flipHorizontal(), "flipHorizontal can be cleared");

	check(!all.flipVertical(), "flipVertical defaults to false");
	all.flipVertical(true);
	check(all.flipVertical(), "flipVertical setter/getter");
	all.flipVertical(false);
	check(!all.flipVertical(), "flipVertical can be cleared");

	// ---------------------------------------------------------- rendering
	hal_stub_reset_display();
	hal_stub_reset_input();
	int rc = hal_display_init(HAL_DISPLAY_W, HAL_DISPLAY_H);
	check(rc == HAL_OK, "display init");
	if (rc != HAL_OK) return 1;

	Game game(sceneFactory, HAL_DISPLAY_W, HAL_DISPLAY_H);
	game.create();

	game.render();  // draw (nothing yet) then create the scene
	check(g_scene != nullptr, "scene created on the first frame");
	game.render();  // draw the patch

	// Destination columns: [0,2) [2,18) [18,20); rows: [0,2) [2,14) [14,16).
	checkColor(0, 0, kTL, "top-left corner");
	checkColor(1, 1, kTL, "top-left corner stays 2x2");
	checkColor(19, 0, kTR, "top-right corner");
	checkColor(0, 15, kBL, "bottom-left corner");
	checkColor(19, 15, kBR, "bottom-right corner");

	checkColor(10, 0, kT, "top edge stretches horizontally");
	checkColor(10, 15, kB, "bottom edge stretches horizontally");
	checkColor(0, 8, kL, "left edge stretches vertically");
	checkColor(19, 8, kR, "right edge stretches vertically");

	checkColor(10, 8, kC, "centre stretches both ways");
	checkColor(2, 2, kC, "centre starts at the inner rect");
	checkColor(17, 13, kC, "centre reaches the far inner corner");
	checkColor(20, 0, 0x00000000u, "outside the patch is background");

	// Horizontal flip swaps the left/right source regions.
	g_scene->patch->flipHorizontal(true);
	game.render();
	checkColor(0, 0, kTR, "h-flip: top-left shows the top-right source");
	checkColor(19, 0, kTL, "h-flip: top-right shows the top-left source");
	checkColor(0, 8, kR, "h-flip: left edge shows the right source");
	checkColor(10, 0, kT, "h-flip: top edge unchanged");
	checkColor(10, 8, kC, "h-flip: centre unchanged");

	// Vertical flip on top of it mirrors the other axis too.
	g_scene->patch->flipVertical(true);
	game.render();
	checkColor(0, 0, kBR, "both flips: top-left shows bottom-right");
	checkColor(19, 0, kBL, "both flips: top-right shows bottom-left");
	checkColor(0, 15, kTR, "both flips: bottom-left shows top-right");
	checkColor(19, 15, kTL, "both flips: bottom-right shows top-left");
	checkColor(10, 0, kB, "both flips: top edge shows the bottom source");
	checkColor(10, 15, kT, "both flips: bottom edge shows the top source");
	checkColor(0, 8, kR, "both flips: left edge shows the right source");
	checkColor(19, 8, kL, "both flips: right edge shows the left source");
	checkColor(10, 8, kC, "both flips: centre unchanged");

	game.destroy();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("nine_patch: all %d checks passed\n", g_checks);
	return 0;
}
