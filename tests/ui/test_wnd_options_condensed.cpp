// Tests for the SPD windows WndOptionsCondensed port.
//
// WHAT THIS PINS
//  1. The condensed layout really runs (the derived constructor rebuilds the
//     body, since C++ does not dispatch to it from the base constructor).
//  2. Short options share one row; the shortest buttons are grown until the
//     row fills WIDTH_L, and the buttons never overlap.
//  3. Many options wrap into several rows with at most five buttons each.
//  4. hasInfo() is forced false -- Java does the same ("no room").

#include <cstdio>
#include <string>
#include <vector>

#include "hal/hal.h"
#include "hal_stub.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RedButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndOptionsCondensed.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Scene.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::PixelScene;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::RedButton;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::Window;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::windows::WndOptionsCondensed;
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

class ProbeCondensed : public WndOptionsCondensed {
public:
	ProbeCondensed(const std::string& title, const std::string& message,
	               const std::vector<std::string>& options)
	    : WndOptionsCondensed(title, message, options) {}

	bool infoAt(int index) { return hasInfo(index); }
};

std::vector<spd::Ref<RedButton>> buttonsOf(Window* wnd, int first, int count) {
	std::vector<spd::Ref<RedButton>> buttons;
	for (int i = 0; i < count; ++i) {
		auto button = std::static_pointer_cast<RedButton>(wnd->get(first + i));
		if (button) buttons.push_back(button);
	}
	return buttons;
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

	// ------------------------------------------- 1: three short options
	const std::vector<std::string> shortOptions{"A", "B", "C"};
	auto wnd = spd::makeRef<ProbeCondensed>("", "Msg", shortOptions);
	g_scene->add(wnd);

	checkEq(wnd->width(), 144, "condensed landscape uses WIDTH_L");
	check(!wnd->infoAt(0), "condensed hasInfo is always false");

	// Empty title: message at 3, buttons from 4.
	auto row = buttonsOf(wnd.get(), 4, 3);
	checkEq(static_cast<int>(row.size()), 3, "three buttons were laid out");
	if (row.size() == 3) {
		check(row[0]->top() == row[1]->top() &&
		          row[1]->top() == row[2]->top(),
		      "short options share one row");
		check(row[0]->left() < row[1]->left() &&
		          row[1]->left() < row[2]->left(),
		      "buttons are placed left to right");
		for (const auto& button : row) {
			check(button->width() > button->reqWidth(),
			      "the shortest buttons grow to fill the row");
		}
		check(row[2]->left() + row[2]->width() <= 144.5f,
		      "the row fits inside WIDTH_L");
	}

	// --------------------------------------------- 2: many short options
	std::vector<std::string> many;
	for (int i = 1; i <= 12; ++i) {
		many.push_back("Opt " + std::to_string(i));
	}
	auto multi = spd::makeRef<ProbeCondensed>("", "Many", many);
	g_scene->add(multi);

	auto all = buttonsOf(multi.get(), 4, 12);
	checkEq(static_cast<int>(all.size()), 12, "all twelve buttons exist");

	// Group by row (buttons are added row by row, so tops are non-decreasing).
	std::vector<float> rowTops;
	std::vector<int> rowCounts;
	for (const auto& button : all) {
		if (rowTops.empty() || button->top() != rowTops.back()) {
			rowTops.push_back(button->top());
			rowCounts.push_back(0);
		}
		++rowCounts.back();
	}
	check(rowTops.size() > 1, "twelve options wrap into several rows");
	for (int count : rowCounts) {
		check(count <= 5, "a row never holds more than five buttons");
	}

	// No overlap inside each row.
	for (size_t i = 1; i < all.size(); ++i) {
		if (all[i]->top() == all[i - 1]->top()) {
			check(all[i]->left() >= all[i - 1]->left() + all[i - 1]->width(),
			      "buttons in one row do not overlap");
		}
	}

	checkEq(multi->height(),
	        static_cast<int>(all.back()->top() + all.back()->height()),
	        "window height is the last row bottom");

	game.destroy();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wnd_options_condensed: all %d checks passed\n", g_checks);
	return 0;
}
