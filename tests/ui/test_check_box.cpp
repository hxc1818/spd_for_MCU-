// Tests for the SPD ui CheckBox port.
//
// WHAT THIS PINS
//  1. A new CheckBox is unchecked, has the 12x12 checkbox icon, and keeps the
//     rectangle it was given.
//  2. layout() puts the icon against the right margin and keeps the label
//     clear of it; a narrow rectangle shrinks the label instead of overlapping.
//  3. A click toggles the state (and still runs the StyledButton callback);
//     clicking outside does nothing.
//  4. checked(bool) only swaps the icon when the value really changes.

#include <cstdio>
#include <string>

#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/CheckBox.h"
#include "game/com/watabou/input/PointerEvent.h"
#include "game/com/watabou/noosa/BitmapText.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/Scene.h"
#include "game/com/watabou/noosa/Texture.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::CheckBox;
using spd::game::com::watabou::input::PointerEvent;
using spd::game::com::watabou::noosa::BitmapText;
using spd::game::com::watabou::noosa::Game;
using spd::game::com::watabou::noosa::Image;
using spd::game::com::watabou::noosa::Scene;
using spd::game::com::watabou::noosa::Texture;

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

// Exposes the protected StyledButton children the assertions need.
class ProbeCheckBox : public CheckBox {
public:
	explicit ProbeCheckBox(const std::string& label) : CheckBox(label) {}

	Image* iconImage() const { return icon_.get(); }
	BitmapText* labelText() const { return text_.get(); }
};

spd::Ref<Scene> g_scene;

spd::Ref<Scene> sceneFactory() {
	g_scene = spd::makeRef<Scene>();
	return g_scene;
}

void clickPointer(int x, int y, int button) {
	PointerEvent::addPointerEvent(spd::makeRef<PointerEvent>(
	    x, y, 0, PointerEvent::Type::DOWN, button));
	PointerEvent::addPointerEvent(spd::makeRef<PointerEvent>(
	    x, y, 0, PointerEvent::Type::UP, button));
	PointerEvent::processPointerEvents();
}

}  // namespace

int main() {
	Game game(sceneFactory, 480, 320);
	game.create();
	game.render();

	check(g_scene != nullptr, "scene factory ran");

	auto box = spd::makeRef<ProbeCheckBox>("TEST");
	g_scene->add(box);
	box->init();
	box->setRect(10.0f, 10.0f, 80.0f, 20.0f);

	Image* icon = box->iconImage();
	BitmapText* label = box->labelText();
	check(icon != nullptr, "the checkbox has an icon");
	check(label != nullptr, "the checkbox has a label");
	if (icon == nullptr || label == nullptr) {
		game.destroy();
		return 1;
	}

	// ------------------------------------------------- 1: initial state
	check(!box->checked(), "a new checkbox is unchecked");
	checkNear(icon->width, 12.0f, "the unchecked icon is 12 px wide");
	checkNear(icon->height, 12.0f, "the unchecked icon is 12 px high");
	checkNear(box->width(), 80.0f, "the rectangle width is kept");
	checkNear(box->height(), 20.0f, "the rectangle height is kept");

	// ------------------------------------------------------- 2: layout
	// margin = (20 - 12) / 2 = 4 -> icon at x + 80 - 4 - 12 = 74, y + 4.
	checkNear(icon->x, 74.0f, "the icon hugs the right margin");
	checkNear(icon->y, 14.0f, "the icon is vertically centred");
	check(label->x + label->widthScaled() <= icon->x,
	      "the label does not overlap the icon");

	box->setRect(10.0f, 10.0f, 30.0f, 20.0f);
	// The shrink loop replaces the BitmapText, so re-read the child.
	BitmapText* narrowLabel = box->labelText();
	check(narrowLabel != nullptr, "the narrow checkbox still has a label");
	if (narrowLabel != nullptr) {
		check(narrowLabel->x + narrowLabel->widthScaled() <= icon->x,
		      "a narrow checkbox shrinks the label to fit");
		check(narrowLabel->text() == "TEST",
		      "shrinking keeps the label text");
	}

	// ------------------------------------------------------ 3: clicking
	int clicks = 0;
	box->setOnClick([&clicks] { ++clicks; });

	box->setRect(10.0f, 10.0f, 80.0f, 20.0f);
	const spd::Ref<Texture> uncheckedTexture = icon->texture;

	clickPointer(20, 20, PointerEvent::LEFT);
	check(box->checked(), "a click checks the box");
	check(clicks == 1, "a click still runs the StyledButton callback");
	check(icon->texture != uncheckedTexture, "checking swaps the icon");

	clickPointer(5, 5, PointerEvent::LEFT);
	check(box->checked(), "a click outside leaves the box checked");
	check(clicks == 1, "a click outside does not run the callback");

	clickPointer(20, 20, PointerEvent::LEFT);
	check(!box->checked(), "a second click unchecks the box");
	check(clicks == 2, "the callback runs on every click");
	check(icon->texture == uncheckedTexture,
	      "unchecking restores the unchecked icon");

	// ------------------------------------------------ 4: checked(bool)
	box->checked(true);
	const spd::Ref<Texture> checkedTexture = icon->texture;
	check(box->checked(), "checked(true) checks the box");
	box->checked(true);
	check(icon->texture == checkedTexture,
	      "checked(true) again does not rebuild the icon");
	box->checked(false);
	check(!box->checked(), "checked(false) unchecks the box");
	check(icon->texture == uncheckedTexture,
	      "checked(false) restores the unchecked icon");

	game.destroy();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("check_box: all %d checks passed\n", g_checks);
	return 0;
}
