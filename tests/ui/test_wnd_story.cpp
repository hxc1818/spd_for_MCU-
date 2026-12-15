// Tests for the SPD windows WndStory port.
//
// WHAT THIS PINS
//  1. The SCROLL-chromed window is WIDTH_L wide in landscape, holds one
//     inverted text block, and is as tall as the text bottom + MARGIN.
//  2. setDelays() hides the shadow, chrome and text while the appear delay
//     runs, and back/click does not close the window during it.
//  3. update() restores the content once the delay elapses; then a click on
//     the story blocker closes the window.

#include <cstdio>
#include <string>

#include "hal/hal.h"
#include "hal_stub.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndStory.h"
#include "game/com/watabou/input/PointerEvent.h"
#include "game/com/watabou/noosa/BitmapText.h"
#include "game/com/watabou/noosa/ColorBlock.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/NinePatch.h"
#include "game/com/watabou/noosa/Scene.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::windows::WndStory;
using spd::game::com::watabou::input::PointerEvent;
using spd::game::com::watabou::noosa::BitmapText;
using spd::game::com::watabou::noosa::ColorBlock;
using spd::game::com::watabou::noosa::Game;
using spd::game::com::watabou::noosa::NinePatch;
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

class ProbeStory : public WndStory {
public:
	explicit ProbeStory(const std::string& text) : WndStory(text) {}

	NinePatch* chromePatch() const { return chrome.get(); }
	ColorBlock* shadowPatch() const { return shadow.get(); }
};

void sendPointer(int x, int y, int id, PointerEvent::Type type, int button) {
	PointerEvent::addPointerEvent(
	    spd::makeRef<PointerEvent>(x, y, id, type, button));
	PointerEvent::processPointerEvents();
}

void clickAt(int x, int y) {
	sendPointer(x, y, 0, PointerEvent::Type::DOWN, PointerEvent::LEFT);
	sendPointer(x, y, 0, PointerEvent::Type::UP, PointerEvent::LEFT);
}

void step(Game& game, int frames) {
	game.setFrameDelta(0.2f);
	for (int i = 0; i < frames; ++i) {
		game.render();
	}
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

	// ------------------------------------------------------- 1: layout
	auto wnd = spd::makeRef<ProbeStory>("A story");
	g_scene->add(wnd);

	checkEq(wnd->width(), 180, "landscape uses WIDTH_L");
	check(wnd->chromePatch() != nullptr && wnd->chromePatch()->visible,
	      "the scroll chrome is visible");

	auto* tf = static_cast<BitmapText*>(wnd->get(3).get());
	check(tf != nullptr, "the story adds a text block");
	if (tf != nullptr) {
		check(tf->text() == "A story", "the text block keeps the story");
		check(tf->rm == -1.0f && tf->ra == 1.0f, "the story text is inverted");
		checkEq(wnd->height(),
		        static_cast<int>(tf->y + tf->heightScaled()) + 2,
		        "height is the text bottom + MARGIN");
	}

	// The blocker added by WndStory (after the text) is the click target.
	const spd::Ref<spd::game::com::watabou::noosa::Gizmo> storyBlocker =
	    wnd->get(4);
	check(storyBlocker != nullptr, "the story adds its own click blocker");

	// ------------------------------------------------ 2: appear delay
	check(wnd->setDelays(0.5f, 0.0f) == wnd.get(), "setDelays returns this");
	check(!wnd->chromePatch()->visible, "the chrome is hidden during the delay");
	check(!wnd->shadowPatch()->visible, "the shadow is hidden during the delay");
	if (tf != nullptr) {
		check(!tf->visible, "the text is hidden during the delay");
	}

	clickAt(10, 10);
	check(wnd->exists, "a click does not close during the appear delay");
	wnd->onBackPressed();
	check(wnd->exists, "back does not close during the appear delay");

	// ------------------------------------------------- 3: delay elapses
	step(game, 3);  // 3 * 0.2s >= 0.5s
	check(wnd->chromePatch()->visible, "the chrome re-appears");
	check(wnd->shadowPatch()->visible, "the shadow re-appears");
	if (tf != nullptr) {
		check(tf->visible, "the text re-appears");
	}

	clickAt(10, 10);
	check(!wnd->exists, "a click closes the story after the delay");

	game.destroy();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wnd_story: all %d checks passed\n", g_checks);
	return 0;
}
