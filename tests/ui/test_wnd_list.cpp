// Tests for the SPD windows WndList port.
//
// WHAT THIS PINS
//  1. Every item becomes a "-item" text block, stacked with GAP between them
//     and MARGIN at the top and bottom.
//  2. The window width is the widest block + 2*MARGIN (dotWidth is 0), and the
//     height is the final cursor + MARGIN.
//  3. An empty list still produces the 2*MARGIN square.

#include <cstdio>
#include <string>
#include <vector>

#include "hal/hal.h"
#include "hal_stub.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndList.h"
#include "game/com/watabou/noosa/BitmapText.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Scene.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::Window;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::windows::WndList;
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
	game.render();

	check(g_scene != nullptr, "scene created on the first frame");

	// --------------------------------------------------- 1: three items
	const std::vector<std::string> items{"One", "Two", "Three"};
	auto wnd = spd::makeRef<WndList>(items);
	g_scene->add(wnd);

	float expectedPos = 4.0f;
	float expectedMaxWidth = 0.0f;
	for (size_t i = 0; i < items.size(); ++i) {
		if (i > 0) expectedPos += 4.0f;

		BitmapText* item = textAt(wnd.get(), 3 + static_cast<int>(i));
		check(item != nullptr, "each list item adds a text block");
		if (item == nullptr) continue;

		check(item->text() == "-" + items[i],
		      "the item text is prefixed with a dash");
		checkEq(static_cast<int>(item->y),
		        static_cast<int>(expectedPos),
		        "items stack with GAP between them");

		expectedPos += item->heightScaled();
		if (item->widthScaled() > expectedMaxWidth) {
			expectedMaxWidth = item->widthScaled();
		}
	}

	checkEq(wnd->width(), static_cast<int>(expectedMaxWidth) + 8,
	        "window width is the widest item + 2*MARGIN");
	checkEq(wnd->height(), static_cast<int>(expectedPos) + 4,
	        "window height is the final cursor + MARGIN");

	// ------------------------------------------------------ 2: empty list
	const std::vector<std::string> none;
	WndList empty(none);
	checkEq(empty.width(), 8, "an empty list is 2*MARGIN wide");
	checkEq(empty.height(), 8, "an empty list is 2*MARGIN tall");

	game.destroy();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wnd_list: all %d checks passed\n", g_checks);
	return 0;
}
