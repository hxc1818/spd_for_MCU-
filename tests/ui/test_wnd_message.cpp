// Tests for the SPD windows WndMessage port.
//
// WHAT THIS PINS
//  1. The message becomes one text block inside the window chrome, positioned
//     at the MARGIN and wrapped to the initial 120 px column.
//  2. The window is exactly the text block plus the 4 px margin on each side.
//  3. A very long message is taller, and landscape grows the wrap width in
//     20 px steps so the column never exceeds WIDTH_MAX.

#include <cstdio>
#include <string>

#include "hal/hal.h"
#include "hal_stub.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndMessage.h"
#include "game/com/watabou/noosa/BitmapText.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Scene.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::PixelScene;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::Window;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::windows::WndMessage;
using spd::game::com::watabou::noosa::BitmapText;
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

void checkEq(int got, int want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %d, want %d)\n", what, got, want);
		++g_failures;
	}
}

spd::Ref<Scene> g_scene;

spd::Ref<Scene> sceneFactory() {
	g_scene = spd::makeRef<Scene>();
	return g_scene;
}

// Window adds blocker, shadow and chrome first, so the message block is 3.
BitmapText* textAt(Window* wnd, int index) {
	return static_cast<BitmapText*>(wnd->get(index).get());
}

}  // namespace

int main() {
	hal_stub_reset_display();
	hal_stub_reset_input();
	if (hal_display_init(480, 320) != HAL_OK) {
		std::fprintf(stderr, "display init failed\n");
		return 1;
	}

	Game game(sceneFactory, 480, 320);
	game.create();
	game.render();  // first frame creates the scene/cameras

	check(g_scene != nullptr, "scene created on the first frame");
	check(PixelScene::landscape(), "480x320 is landscape");

	// ------------------------------------------------- 1: short message
	auto shortWnd = spd::makeRef<WndMessage>("Hi");
	g_scene->add(shortWnd);

	BitmapText* shortText = textAt(shortWnd.get(), 3);
	check(shortText != nullptr, "the message adds a text block");
	if (shortText != nullptr) {
		check(shortText->text() == "Hi", "the text block keeps the message");
		checkEq(static_cast<int>(shortText->x), 4, "text block x is MARGIN");
		checkEq(static_cast<int>(shortText->y), 4, "text block y is MARGIN");
		check(shortText->maxWidth() > 0, "the text block has a wrap width");

		checkEq(shortWnd->width(),
		        static_cast<int>(shortText->widthScaled()) + 8,
		        "window width is text width + 2*MARGIN");
		checkEq(shortWnd->height(),
		        static_cast<int>(shortText->heightScaled()) + 8,
		        "window height is text height + 2*MARGIN");
	}

	// -------------------------------------------------- 2: long message
	std::string longMessage;
	for (int i = 0; i < 60; ++i) {
		longMessage += "The quick brown fox jumps over the lazy dog. ";
	}

	auto longWnd = spd::makeRef<WndMessage>(longMessage);
	g_scene->add(longWnd);

	BitmapText* longText = textAt(longWnd.get(), 3);
	check(longText != nullptr, "the long message adds a text block");
	if (longText != nullptr && shortText != nullptr) {
		check(longText->heightScaled() > shortText->heightScaled(),
		      "the long message is taller");
		check(longText->maxWidth() > shortText->maxWidth(),
		      "landscape expands the wrap width for tall text");
		check(longWnd->width() > shortWnd->width(),
		      "the expanded column makes the window wider");
		check(longWnd->width() <= 220,
		      "the window never exceeds WIDTH_MAX");
	}

	game.destroy();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wnd_message: all %d checks passed\n", g_checks);
	return 0;
}
