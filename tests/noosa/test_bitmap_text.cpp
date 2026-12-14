// Tests for BitmapText: the built-in 5x7 ASCII font, its metrics, wrapping and
// the software-rendered draw path.
//
// WHAT THIS PINS
//  1. Empty text measures to zero: width 0, height 0, zero lines.
//  2. A single line "PLAY" is 4 glyphs at a 6 px pitch minus the trailing gap
//     = 23 px wide, 7 px tall.
//  3. '\n' and maxWidth wrapping both produce several lines, and a wrapped
//     text never measures wider than maxWidth (long words break per character).
//  4. Draw goes through Renderer::drawTexture with the Visual lighting path:
//     white glyph texels under hardlight(red) become red pixels inside the text
//     box while the surrounding framebuffer stays background.

#include <cstdio>
#include <string>

#include "hal/hal.h"
#include "hal_stub.h"

#include "game/com/watabou/noosa/BitmapText.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Scene.h"

using namespace spd::game::com::watabou;
using noosa::BitmapText;
using noosa::Game;
using noosa::Scene;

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

uint16_t fbAt(int x, int y) {
	return hal_stub_fb()[y * HAL_DISPLAY_W + x];
}

class TextScene : public Scene {
public:
	spd::Ref<BitmapText> label;

	void create() override {
		Scene::create();
		label = spd::makeRef<BitmapText>("PLAY");
		label->x = 10;
		label->y = 10;
		// White glyph texels multiplied by pure red => red pixels.
		label->hardlight(0xFF0000);
		add(label);
	}
};

spd::Ref<TextScene> g_scene;

spd::Ref<Scene> sceneFactory() {
	g_scene = spd::makeRef<TextScene>();
	return g_scene;
}

}  // namespace

int main() {
	// ------------------------------------------------ metrics, no renderer
	{
		BitmapText empty;
		checkEq(static_cast<int>(empty.width), 0, "empty text width");
		checkEq(static_cast<int>(empty.height), 0, "empty text height");
		checkEq(empty.lineCount(), 0, "empty text has no lines");
	}
	{
		BitmapText play("PLAY");
		// 4 glyphs at a 6 px pitch, minus the trailing 1 px gap.
		checkEq(static_cast<int>(play.width), 23, "PLAY width");
		checkEq(static_cast<int>(play.height), 7, "PLAY height");
		checkEq(play.lineCount(), 1, "PLAY is one line");
		check(play.baseLine() == 6.0f, "baseline is row 6");
		check(play.text() == "PLAY", "text getter returns the string");
	}
	{
		BitmapText two("AB\nCD");
		checkEq(two.lineCount(), 2, "newline starts a second line");
		checkEq(static_cast<int>(two.width), 11, "two glyphs per line");
		checkEq(static_cast<int>(two.height), 15, "two lines at 8 px pitch");
	}
	{
		BitmapText wrapped("HELLO WORLD");
		wrapped.maxWidth(35);
		check(wrapped.lineCount() > 1, "maxWidth wraps onto several lines");
		check(wrapped.width <= 35.0f, "wrapped width stays within maxWidth");
		checkEq(wrapped.maxWidth(), 35, "maxWidth getter");
		wrapped.maxWidth(0);
		checkEq(wrapped.lineCount(), 1, "maxWidth 0 disables wrapping");
	}
	{
		BitmapText longWord("ABCDEFGHIJ");
		longWord.maxWidth(20);
		check(longWord.lineCount() > 1, "a long word breaks at characters");
		check(longWord.width <= 20.0f, "broken word stays within maxWidth");
	}
	{
		BitmapText sized("A");
		sized.setPixelSize(14);
		check(sized.scale.x == 2.0f && sized.scale.y == 2.0f,
		      "setPixelSize(14) scales by 2");
		sized.setPixelSize(0);
		check(sized.scale.x == (1.0f / 7.0f),
		      "setPixelSize clamps to at least one pixel");
	}

	// ------------------------------------------------ draw through headless Game
	hal_stub_reset_display();
	hal_stub_reset_input();
	const int rc = hal_display_init(HAL_DISPLAY_W, HAL_DISPLAY_H);
	check(rc == HAL_OK, "display init");
	if (rc != HAL_OK) return 1;

	Game game(sceneFactory, HAL_DISPLAY_W, HAL_DISPLAY_H);
	game.create();

	// Frame 1 draws before the scene switch; the scene is created in step().
	game.render();
	check(g_scene != nullptr, "scene created on the first frame");

	// Frame 2 draws the scene.
	game.render();

	// Text box for "PLAY" at (10,10), scale 1: x 10..32, y 10..16.
	const int x0 = 10;
	const int y0 = 10;
	const int w = 23;
	const int h = 7;
	int lit = 0;
	for (int y = y0; y < y0 + h; ++y) {
		for (int x = x0; x < x0 + w; ++x) {
			if (fbAt(x, y) == 0xF800) ++lit;
		}
	}
	check(lit > 0, "red glyph pixels inside the text box");
	check(lit < w * h, "glyph holes leave background inside the box");

	// Column 5 of the first glyph cell is the inter-character gap.
	checkEq(fbAt(x0 + 5, y0), 0, "inter-character gap is background");
	checkEq(fbAt(x0 - 1, y0), 0, "left of the box is background");
	checkEq(fbAt(x0 + w, y0), 0, "right of the box is background");
	checkEq(fbAt(x0, y0 - 1), 0, "above the box is background");
	checkEq(fbAt(x0, y0 + h), 0, "below the box is background");

	game.destroy();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("bitmap_text: all %d checks passed\n", g_checks);
	return 0;
}
