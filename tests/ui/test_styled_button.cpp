// Tests for the SPD ui StyledButton / RedButton ports.
//
// WHAT THIS PINS
//  1. create() builds a skinned button: reqWidth/reqHeight are positive for
//     StyledButton and RedButton, text() replaces the label and re-measures,
//     textColor() retints the label and icon() adds an Image and grows the
//     requested width.
//  2. enable(false) deactivates the button and drops its alpha; enable(true)
//     restores both.
//  3. A left click inside the rectangle fires the click callback, and a
//     disabled button does not; a right click never runs the left callback.
//  4. A headless Game/Renderer frame draws the RedButton chrome and its text
//     inside the component rectangle.

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <vector>

#include "hal/hal.h"
#include "hal_stub.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Chrome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RedButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/StyledButton.h"
#include "game/com/watabou/input/PointerEvent.h"
#include "game/com/watabou/noosa/BitmapText.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/Scene.h"

using namespace spd::game::com::watabou;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::Chrome;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::RedButton;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::StyledButton;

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

spd::Ref<noosa::Scene> g_scene;

spd::Ref<noosa::Scene> sceneFactory() {
	g_scene = spd::makeRef<noosa::Scene>();
	return g_scene;
}

// Exposes the protected label Visual so the test can observe textColor().
class ProbeStyledButton : public StyledButton {
public:
	ProbeStyledButton(Chrome::Type type, const std::string& label, int size)
	    : StyledButton(type, label, size) {}

	noosa::BitmapText* labelText() const { return text_.get(); }
};

void sendPointer(int x, int y, int id, input::PointerEvent::Type type,
                 int button) {
	input::PointerEvent::addPointerEvent(
	    spd::makeRef<input::PointerEvent>(x, y, id, type, button));
	input::PointerEvent::processPointerEvents();
}

void clickPointer(int x, int y, int button) {
	sendPointer(x, y, 0, input::PointerEvent::Type::DOWN, button);
	sendPointer(x, y, 0, input::PointerEvent::Type::UP, button);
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
	if (!g_scene) return 1;

	// ------------------------------------------- 1: metrics, label, icon
	auto grey = StyledButton::create(Chrome::Type::GREY_BUTTON_TR, "OK", 9);
	g_scene->add(grey);
	grey->setRect(20.0f, 20.0f, 80.0f, 24.0f);

	check(grey->reqWidth() > 0.0f, "StyledButton reqWidth is positive");
	check(grey->reqHeight() > 0.0f, "StyledButton reqHeight is positive");

	const float shortWidth = grey->reqWidth();
	grey->text("A much longer label");
	check(grey->text() == "A much longer label", "text() replaces the label");
	check(grey->reqWidth() > shortWidth, "a longer label increases reqWidth");

	// textColor() hardlights the label Visual.
	auto probe =
	    spd::makeRef<ProbeStyledButton>(Chrome::Type::GREY_BUTTON, "Tint", 9);
	probe->init();
	g_scene->add(probe);
	probe->setRect(20.0f, 90.0f, 80.0f, 24.0f);
	noosa::BitmapText* label = probe->labelText();
	check(label != nullptr, "the label child exists after init");
	if (label != nullptr) {
		const float untintedGm = label->gm;
		probe->textColor(0xFF0000);
		check(label->gm != untintedGm, "textColor changes the label tint");
		check(label->gm == 0.0f && label->bm == 0.0f,
		      "textColor(red) zeroes green and blue");
	}

	auto iconImage = spd::makeRef<noosa::Image>();
	iconImage->width = 6.0f;
	iconImage->height = 6.0f;
	const float withoutIcon = grey->reqWidth();
	grey->icon(iconImage);
	check(grey->icon() == iconImage, "icon() stores the image");
	check(grey->reqWidth() > withoutIcon, "an icon increases reqWidth");
	grey->icon(nullptr);
	check(grey->icon() == nullptr, "icon(nullptr) removes the image");

	grey->enable(false);
	check(!grey->active, "enable(false) deactivates the button");
	check(grey->alpha() < 0.5f, "enable(false) lowers the alpha");
	grey->enable(true);
	check(grey->active, "enable(true) reactivates the button");
	check(grey->alpha() > 0.5f, "enable(true) restores the alpha");

	// ------------------------------------------------- 2: click callback
	int clicks = 0;
	auto clickable = StyledButton::create(Chrome::Type::GREY_BUTTON, "Click", 9);
	g_scene->add(clickable);
	clickable->setRect(140.0f, 20.0f, 80.0f, 24.0f);
	clickable->setOnClick([&clicks]() { ++clicks; });

	clickPointer(150, 30, input::PointerEvent::LEFT);
	checkEq(clicks, 1, "left click fires the callback");

	clickable->enable(false);
	clickPointer(150, 30, input::PointerEvent::LEFT);
	checkEq(clicks, 1, "a disabled button does not fire the callback");

	clickable->enable(true);
	clickPointer(150, 30, input::PointerEvent::LEFT);
	checkEq(clicks, 2, "a re-enabled button fires again");

	clickPointer(150, 30, input::PointerEvent::RIGHT);
	checkEq(clicks, 2, "right click does not fire the left callback");

	// ------------------------------------------------ 3: RedButton draw
	auto red = RedButton::create("Draw", 9);
	g_scene->add(red);
	red->setRect(20.0f, 20.0f, 80.0f, 24.0f);
	check(red->reqWidth() > 0.0f, "RedButton reqWidth is positive");
	check(red->reqHeight() > 0.0f, "RedButton reqHeight is positive");

	// Move it clear of the other buttons before drawing.
	red->setRect(20.0f, 120.0f, 80.0f, 24.0f);

	game.render();  // draw the buttons

	int lit = 0;
	for (int y = 120; y < 144; ++y) {
		for (int x = 20; x < 100; ++x) {
			if (fbAt(x, y) != 0) ++lit;
		}
	}
	check(lit > 0, "RedButton draws non-zero pixels inside its rectangle");
	check(fbAt(60, 132) != 0, "RedButton centre is drawn");

	std::vector<uint16_t> withText(
	    static_cast<size_t>(HAL_DISPLAY_W) * HAL_DISPLAY_H);
	const uint16_t* fb = hal_stub_fb();
	std::copy(fb, fb + withText.size(), withText.begin());

	red->text("");
	game.render();

	int changed = 0;
	for (int y = 120; y < 144; ++y) {
		for (int x = 20; x < 100; ++x) {
			const size_t at = static_cast<size_t>(y) * HAL_DISPLAY_W + x;
			if (fbAt(x, y) != withText[at]) ++changed;
		}
	}
	check(changed > 0, "the RedButton label contributes drawn pixels");

	game.destroy();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("styled_button: all %d checks passed\n", g_checks);
	return 0;
}
