// Tests for the SPD ui OptionSlider port.
//
// WHAT THIS PINS
//  1. Two-phase construction: the constructor builds no children, init() adds
//     the 6 fixed children (background, title, min/max labels, track, pointer
//     area) plus one tick per value plus the knob, and a second init() is a
//     no-op.
//  2. enable(false) deactivates the slider (and with it the pointer area);
//     enable(true) restores it.
//  3. A click maps the pointer position onto the nearest tick and calls
//     onChange() once; the min/max edges select the min/max values; pointer
//     down plays the click seam.
//  4. A drag updates the knob before release and commits the dragged position
//     on release.
//  5. setSelectedValue() stores the value.
//  6. A range with min > max is clamped to one value and deactivated.
//  7. A headless frame paints the slider, and moving the knob changes the
//     drawn pixels.

#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "hal/hal.h"
#include "hal_stub.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/OptionSlider.h"
#include "game/com/watabou/input/PointerEvent.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Scene.h"

using namespace spd::game::com::watabou;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::OptionSlider;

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

// Concrete slider: OptionSlider::onChange is pure virtual.
class ProbeSlider : public OptionSlider {
public:
	ProbeSlider(const std::string& title, const std::string& minTxt,
	            const std::string& maxTxt, int minVal, int maxVal)
	    : OptionSlider(title, minTxt, maxTxt, minVal, maxVal) {}

	int changes = 0;

protected:
	void onChange() override { ++changes; }
};

spd::Ref<noosa::Scene> g_scene;

spd::Ref<noosa::Scene> sceneFactory() {
	g_scene = spd::makeRef<noosa::Scene>();
	return g_scene;
}

void sendPointer(int x, int y, int id, input::PointerEvent::Type type,
                 int button) {
	input::PointerEvent::addPointerEvent(
	    spd::makeRef<input::PointerEvent>(x, y, id, type, button));
	input::PointerEvent::processPointerEvents();
}

void clickPointer(int x, int y) {
	sendPointer(x, y, 0, input::PointerEvent::Type::DOWN,
	            input::PointerEvent::LEFT);
	sendPointer(x, y, 0, input::PointerEvent::Type::UP,
	            input::PointerEvent::LEFT);
}

uint16_t fbAt(int x, int y) {
	return hal_stub_fb()[y * HAL_DISPLAY_W + x];
}

}  // namespace

int main() {
	hal_stub_reset_display();
	hal_stub_reset_input();
	const int rc = hal_display_init(HAL_DISPLAY_W, HAL_DISPLAY_H);
	check(rc == HAL_OK, "display init");
	if (rc != HAL_OK) return 1;

	noosa::Game game(sceneFactory, HAL_DISPLAY_W, HAL_DISPLAY_H);
	game.create();
	game.render();  // first frame creates the scene
	check(g_scene != nullptr, "scene created on the first frame");
	if (!g_scene) {
		game.destroy();
		return 1;
	}

	// ------------------------------------- 1: two-phase construction
	auto slider = spd::makeRef<ProbeSlider>("Volume", "0", "10", 0, 10);
	checkEq(slider->length, 0, "the constructor builds no children");
	checkEq(slider->getSelectedValue(), 0, "the selected value starts at 0");

	slider->init();
	// 6 fixed children + 11 ticks + the knob.
	checkEq(slider->length, 18, "init adds the fixed children, ticks and knob");
	slider->init();
	checkEq(slider->length, 18, "a second init does not duplicate children");

	g_scene->add(slider);
	slider->setRect(10.0f, 10.0f, 100.0f, 30.0f);
	checkEq(slider->length, 18, "layout keeps the child count");

	// ------------------------------------------------------- 2: enable
	check(slider->active, "a normal slider is active");
	slider->enable(false);
	check(!slider->active, "enable(false) deactivates the slider");
	clickPointer(50, 20);
	checkEq(slider->changes, 0, "an inactive slider ignores pointer input");
	slider->enable(true);
	check(slider->active, "enable(true) reactivates the slider");

	// -------------------------------------- 3: click maps to the nearest tick
	// Rect (10,10,100,30): tick distance = (100-5)/10 = 9.5.
	const int samplesBefore = hal_stub_sample_count();
	clickPointer(58, 20);
	checkEq(slider->changes, 1, "a click calls onChange once");
	checkEq(slider->getSelectedValue(), 5, "x=58 rounds to tick 5");
	check(hal_stub_sample_count() > samplesBefore,
	      "pointer down plays the click seam");

	clickPointer(10, 20);
	checkEq(slider->getSelectedValue(), 0, "the left edge selects the minimum");
	clickPointer(109, 20);
	checkEq(slider->getSelectedValue(), 10, "the right edge selects the maximum");

	// ------------------------------------------- 4: drag commits on release
	sendPointer(20, 20, 0, input::PointerEvent::Type::DOWN,
	            input::PointerEvent::LEFT);
	checkEq(slider->changes, 3, "pointer down alone does not call onChange");
	// A repeat DOWN with the same pointer id is the drag signal.
	sendPointer(80, 20, 0, input::PointerEvent::Type::DOWN,
	            input::PointerEvent::LEFT);
	sendPointer(80, 20, 0, input::PointerEvent::Type::UP,
	            input::PointerEvent::LEFT);
	checkEq(slider->changes, 4, "the drag release calls onChange once");
	checkEq(slider->getSelectedValue(), 7, "x=80 rounds to tick 7");

	// ------------------------------------------------ 5: setSelectedValue
	slider->setSelectedValue(3);
	checkEq(slider->getSelectedValue(), 3, "setSelectedValue stores the value");

	// ------------------------------------- 6: min > max clamps and disables
	auto clamped = spd::makeRef<ProbeSlider>("Broken", "0", "10", 5, 2);
	clamped->init();
	check(!clamped->active, "min > max deactivates the slider");
	checkEq(clamped->length, 8, "the clamped range has a single tick");
	g_scene->add(clamped);
	clamped->setRect(10.0f, 60.0f, 100.0f, 30.0f);
	clickPointer(50, 70);
	checkEq(clamped->changes, 0, "an inactive clamped slider ignores clicks");
	// Remove it before drawing: with a zero range the tick distance is
	// infinite, so the tick x is NaN (Java draws nothing for NaN vertices).
	g_scene->remove(clamped);

	// --------------------------------------------------------- 7: rendering
	slider->setSelectedValue(0);
	game.render();

	std::vector<uint16_t> leftFrame(
	    static_cast<size_t>(HAL_DISPLAY_W) * HAL_DISPLAY_H);
	const uint16_t* fb = hal_stub_fb();
	for (size_t i = 0; i < leftFrame.size(); ++i) leftFrame[i] = fb[i];

	slider->setSelectedValue(10);
	game.render();

	int changed = 0;
	int lit = 0;
	for (int y = 10; y < 40; ++y) {
		for (int x = 10; x < 110; ++x) {
			const size_t at = static_cast<size_t>(y) * HAL_DISPLAY_W + x;
			if (fbAt(x, y) != 0) ++lit;
			if (fbAt(x, y) != leftFrame[at]) ++changed;
		}
	}
	check(lit > 0, "the slider paints inside its rectangle");
	check(changed > 0, "moving the knob changes the drawn pixels");
	check(fbAt(300, 300) == 0, "nothing is painted outside the rectangle");

	game.destroy();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("option_slider: all %d checks passed\n", g_checks);
	return 0;
}
