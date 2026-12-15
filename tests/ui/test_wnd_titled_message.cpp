// Tests for the SPD windows WndTitledMessage port.
//
// WHAT THIS PINS
//  1. A title bar is added first and the message block sits 2*GAP below it.
//  2. The title label uses Window.TITLE_COLOR (hardlight), and the default
//     window width is WIDTH_MIN for a short message.
//  3. resize() uses the message bottom + 2, exactly like Java.
//  4. A long message widens the column in landscape (up to WIDTH_MAX).
//  5. The icon constructor keeps the text path and drops the icon, because
//     IconTitle is not ported.

#include <cstdio>
#include <string>

#include "hal/hal.h"
#include "hal_stub.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndTitledMessage.h"
#include "game/com/watabou/noosa/BitmapText.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/Scene.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::PixelScene;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::Window;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::windows::TextTitleBar;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::windows::WndTitledMessage;
using spd::game::com::watabou::noosa::BitmapText;
using spd::game::com::watabou::noosa::Game;
using spd::game::com::watabou::noosa::Image;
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

void checkNear(float got, float want, const char* what) {
	++g_checks;
	const float diff = got - want;
	const float dist = diff < 0.0f ? -diff : diff;
	if (dist > 1e-3f) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what,
		             static_cast<double>(got), static_cast<double>(want));
		++g_failures;
	}
}

spd::Ref<Scene> g_scene;

spd::Ref<Scene> sceneFactory() {
	g_scene = spd::makeRef<Scene>();
	return g_scene;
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
	game.render();

	check(g_scene != nullptr, "scene created on the first frame");
	check(PixelScene::landscape(), "480x320 is landscape");

	// ------------------------------------------- 1: title + short message
	auto wnd = spd::makeRef<WndTitledMessage>("Title", "Body");
	g_scene->add(wnd);

	auto* bar = static_cast<TextTitleBar*>(wnd->get(3).get());
	check(bar != nullptr, "the title bar is the first child");
	BitmapText* label = bar != nullptr ? bar->label() : nullptr;
	check(label != nullptr, "the title bar owns a label");
	if (label != nullptr) {
		check(label->text() == "Title", "the title label keeps the title");
		check(label->rm == 1.0f && label->bm < 1.0f,
		      "the title label is hardlighted with TITLE_COLOR");
	}

	auto* body = static_cast<BitmapText*>(wnd->get(4).get());
	check(body != nullptr, "the message block follows the title bar");
	if (body != nullptr && bar != nullptr) {
		check(body->text() == "Body", "the message block keeps the message");
		checkNear(body->y, bar->bottom() + 4.0f,
		          "the message starts 2*GAP below the title bar");
		checkEq(wnd->width(), 120, "a short message keeps WIDTH_MIN");
		checkEq(wnd->height(),
		        static_cast<int>(body->y + body->heightScaled()) + 2,
		        "window height is the message bottom + 2");
	}

	// ------------------------------------------------ 2: long message
	std::string longMessage;
	for (int i = 0; i < 80; ++i) {
		longMessage += "Packing many words into a narrow column. ";
	}

	auto longWnd = spd::makeRef<WndTitledMessage>("Long", longMessage);
	g_scene->add(longWnd);
	check(longWnd->width() > 120, "a long message widens the column");
	check(longWnd->width() <= 220, "the column never exceeds WIDTH_MAX");

	// ------------------------------------------- 3: icon constructor seam
	auto icon = spd::makeRef<Image>();
	auto iconWnd = spd::makeRef<WndTitledMessage>(icon, "Icon title", "Text");
	g_scene->add(iconWnd);
	auto* iconBar = static_cast<TextTitleBar*>(iconWnd->get(3).get());
	check(iconBar != nullptr && iconBar->label() != nullptr,
	      "the icon constructor still renders the title text");
	check(iconWnd->width() == 120, "the icon constructor keeps the text layout");

	game.destroy();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wnd_titled_message: all %d checks passed\n", g_checks);
	return 0;
}
