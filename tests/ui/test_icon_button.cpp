// Tests for the SPD ui IconButton port.
//
// WHAT THIS PINS
//  1. init() adds the hot area first and the icon second, and layout centres
//     the icon inside the button rectangle.
//  2. icon() replaces the image (old removed, new added last) and
//     icon(nullptr) drops it; an icon set before init() keeps Java's order.
//  3. enable(false) deactivates the button and dims the icon; enable(true)
//     restores both.
//  4. A pointer press inside brightens the icon and plays the click seam; the
//     release resets it. A press outside does neither.
//  5. A headless frame paints the icon inside the button rectangle.

#include <cstdint>
#include <cstdio>

#include "hal/hal.h"
#include "hal_stub.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/IconButton.h"
#include "game/com/watabou/input/PointerEvent.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/Scene.h"
#include "game/com/watabou/noosa/Texture.h"

using namespace spd::game::com::watabou;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::IconButton;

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
	if (dist > 1e-4f) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what,
		             static_cast<double>(got), static_cast<double>(want));
		++g_failures;
	}
}

spd::Ref<noosa::Scene> g_scene;

spd::Ref<noosa::Scene> sceneFactory() {
	g_scene = spd::makeRef<noosa::Scene>();
	return g_scene;
}

spd::Ref<noosa::Image> makeIcon(float w, float h) {
	auto img = spd::makeRef<noosa::Image>(noosa::Texture::solid(0xFFFFFFFFu));
	img->width = w;
	img->height = h;
	return img;
}

void sendPointer(int x, int y, int id, input::PointerEvent::Type type,
                 int button) {
	input::PointerEvent::addPointerEvent(
	    spd::makeRef<input::PointerEvent>(x, y, id, type, button));
	input::PointerEvent::processPointerEvents();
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

	// ---------------------------------------- 1: children and centred layout
	auto firstIcon = makeIcon(6.0f, 6.0f);
	auto button = IconButton::create(firstIcon);
	g_scene->add(button);
	button->setRect(10.0f, 10.0f, 40.0f, 20.0f);

	checkEq(button->length, 2, "init adds the hot area and the icon");
	check(button->icon() == firstIcon, "icon() returns the stored image");
	check(button->get(1) == firstIcon, "the icon is the second child");
	checkNear(firstIcon->x, 27.0f, "the icon is centred horizontally");
	checkNear(firstIcon->y, 17.0f, "the icon is centred vertically");

	// ------------------------------------------- 2: replace, remove, defer
	auto secondIcon = makeIcon(4.0f, 4.0f);
	button->icon(secondIcon);
	checkEq(button->length, 2, "replacing the icon keeps two children");
	check(button->icon() == secondIcon, "icon() returns the replacement");
	check(button->get(1) == secondIcon, "the replacement is the last child");
	checkNear(secondIcon->x, 28.0f, "the replacement is re-centred");
	checkNear(secondIcon->y, 18.0f, "the replacement is re-centred vertically");

	button->icon(nullptr);
	checkEq(button->length, 1, "icon(nullptr) removes the icon child");
	check(button->icon() == nullptr, "icon(nullptr) clears the field");

	auto deferredIcon = makeIcon(5.0f, 5.0f);
	auto deferred = spd::makeRef<IconButton>();
	deferred->icon(deferredIcon);
	checkEq(deferred->length, 0, "an icon set before init is not added yet");
	deferred->init();
	checkEq(deferred->length, 2, "init adds the deferred icon");
	check(deferred->get(1) == deferredIcon,
	      "the deferred icon follows the hot area");
	deferred->destroy();

	// ------------------------------------------------------------- 3: enable
	auto enabled = IconButton::create(firstIcon);
	g_scene->add(enabled);
	enabled->setRect(100.0f, 10.0f, 40.0f, 20.0f);

	enabled->enable(false);
	check(!enabled->active, "enable(false) deactivates the button");
	checkNear(firstIcon->am, 0.3f, "enable(false) dims the icon");
	enabled->enable(true);
	check(enabled->active, "enable(true) reactivates the button");
	checkNear(firstIcon->am, 1.0f, "enable(true) restores the icon");

	// ------------------------------------- 4: pointer press brighten/reset
	const int samplesBefore = hal_stub_sample_count();
	sendPointer(110, 20, 0, input::PointerEvent::Type::DOWN,
	            input::PointerEvent::LEFT);
	checkNear(firstIcon->rm, 1.5f, "pointer down brightens the icon");
	check(hal_stub_sample_count() == samplesBefore + 1,
	      "pointer down plays the click seam");

	sendPointer(110, 20, 0, input::PointerEvent::Type::UP,
	            input::PointerEvent::LEFT);
	checkNear(firstIcon->rm, 1.0f, "pointer up resets the icon colour");

	sendPointer(5, 5, 0, input::PointerEvent::Type::DOWN,
	            input::PointerEvent::LEFT);
	checkNear(firstIcon->rm, 1.0f, "a press outside does not brighten");
	check(hal_stub_sample_count() == samplesBefore + 1,
	      "a press outside does not play the click");
	sendPointer(5, 5, 0, input::PointerEvent::Type::UP,
	            input::PointerEvent::LEFT);

	// --------------------------------------------------------- 5: rendering
	game.render();
	check(fbAt(118, 18) != 0, "the icon is painted inside the button");
	check(fbAt(300, 300) == 0, "nothing is painted outside the button");

	game.destroy();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("icon_button: all %d checks passed\n", g_checks);
	return 0;
}
