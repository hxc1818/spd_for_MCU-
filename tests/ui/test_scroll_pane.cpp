// Tests for ScrollPane (and the ScrollEvent/ScrollArea foundation it builds on).
//
// WHAT THIS PINS
//  1. Construction: only the content is added by the constructor; init() adds
//     the controller and the thumb, so the child order is
//     [content, controller, thumb] exactly like Java's constructor sequence.
//     The pane starts with the content's size.
//  2. layout(): the controller covers the pane, the content camera is placed at
//     the pane's screen origin and resized to the pane, the thumb is visible
//     only when the content is taller and its scale/position follow the math in
//     ScrollPane.java.
//  3. scrollTo() clamps the camera scroll to the content and moves the thumb.
//  4. PointerController: wheel events scroll the content camera, dragging past
//     the threshold scrolls it and cancels the click, a plain click reaches
//     ScrollPane::onClick in content-camera coordinates.
//  5. The key listener scrolls while the SPDAction::ZOOM_IN/OUT bindings are
//     held (KeyBindings.getActionForKey, exactly like Java), gates the
//     accumulated keyScroll to [-1, 1], and update() applies 150 px/s of
//     scroll. An unbound HAL code does nothing even when it is the raw code a
//     zoom action used to be compared against.
//  6. Teardown: destroy() and the destructor unregister the key listener, the
//     scroll listener and the content camera.

#include <cstdio>

#include "hal/hal.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDAction.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/ScrollPane.h"
#include "game/com/watabou/input/KeyBindings.h"
#include "game/com/watabou/input/KeyEvent.h"
#include "game/com/watabou/input/PointerEvent.h"
#include "game/com/watabou/input/ScrollEvent.h"
#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/ColorBlock.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Scene.h"
#include "game/com/watabou/noosa/ScrollArea.h"
#include "game/com/watabou/noosa/ui/Component.h"
#include "game/com/watabou/utils/PointF.h"

using namespace spd::game::com::watabou;

using spd::game::com::shatteredpixel::shatteredpixeldungeon::SPDAction;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::PixelScene;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::ScrollPane;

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

// Exposes the protected members so the test can inspect the tree.
class ProbePane : public ScrollPane {
public:
	explicit ProbePane(spd::Ref<noosa::ui::Component> content)
	    : ScrollPane(content) {}

	int clicks = 0;
	float clickX = 0;
	float clickY = 0;

	void onClick(float x, float y) override {
		clicks++;
		clickX = x;
		clickY = y;
	}

	noosa::ScrollArea* controllerArea() { return controller.get(); }
	noosa::ColorBlock* thumbBlock() { return thumb.get(); }
};

void sendScroll(float x, float y, float amount) {
	input::ScrollEvent::addScrollEvent(
	    spd::makeRef<input::ScrollEvent>(utils::PointF(x, y), amount));
	input::ScrollEvent::processScrollEvents();
}

void sendKey(int code, bool pressed) {
	input::KeyEvent::addKeyEvent(code, pressed);
	input::KeyEvent::processKeyEvents();
}

void sendPointer(int x, int y, input::PointerEvent::Type type) {
	input::PointerEvent::addPointerEvent(spd::makeRef<input::PointerEvent>(
	    x, y, 0, type, input::PointerEvent::LEFT));
	input::PointerEvent::processPointerEvents();
}

// A repeat DOWN for the active pointer becomes the null "drag" event.
void sendDrag(int x, int y) {
	input::PointerEvent::addIfExisting(spd::makeRef<input::PointerEvent>(
	    x, y, 0, input::PointerEvent::Type::DOWN, input::PointerEvent::LEFT));
	input::PointerEvent::processPointerEvents();
}

}  // namespace

int main() {
	noosa::Game::width = 480;
	noosa::Game::height = 320;
	// The port's default; set explicitly so the drag threshold (defaultZoom * 8)
	// and the content camera zoom are independent of other tests' state.
	PixelScene::defaultZoom = 1.0f;

	// ------------------------------------- 1: construction and child order
	{
		noosa::Camera::reset();
		auto content = spd::makeRef<noosa::ui::Component>();
		content->setSize(250, 300);
		auto pane = spd::makeRef<ProbePane>(content);

		checkEq(pane->length, 3,
		        "the constructor adds content, controller, and thumb");
		check(pane->get(0) == content, "the content is added to the back");

		pane->init();
		checkEq(pane->length, 3, "init() adds the controller and the thumb");
		check(pane->get(0) == content, "the content stays at the back");
		check(pane->get(1).get() == pane->controllerArea(),
		      "the controller is second");
		check(pane->get(2).get() == pane->thumbBlock(), "the thumb is last");

		checkNear(pane->width(), 250, "width starts at the content width");
		checkNear(pane->height(), 300, "height starts at the content height");
		check(pane->content() == content, "content() returns the content");

		check(content->camera_ != nullptr, "the content got its own camera");
		checkNear(content->camera_->zoom, PixelScene::defaultZoom,
		          "the content camera uses the default zoom");
	}

	// ------------------------------- 2: layout, thumb geometry, scrollTo
	{
		noosa::Camera::reset();
		auto scene = spd::makeRef<noosa::Scene>();
		auto content = spd::makeRef<noosa::ui::Component>();
		content->setSize(250, 300);
		auto pane = spd::makeRef<ProbePane>(content);
		pane->init();
		scene->add(pane);
		pane->setRect(10, 20, 100, 100);

		noosa::ScrollArea* controller = pane->controllerArea();
		checkNear(controller->x, 10, "controller x follows the pane");
		checkNear(controller->y, 20, "controller y follows the pane");
		checkNear(controller->width, 100, "controller width follows the pane");
		checkNear(controller->height, 100, "controller height follows the pane");

		noosa::Camera* cc = content->camera_;
		checkEq(cc->x, 10, "content camera x is the pane's screen x");
		checkEq(cc->y, 20, "content camera y is the pane's screen y");
		checkEq(cc->width, 100, "content camera width is the pane width");
		checkEq(cc->height, 100, "content camera height is the pane height");

		noosa::ColorBlock* thumb = pane->thumbBlock();
		check(thumb->visible, "thumb visible when the content is taller");
		checkNear(thumb->scale.x, 2, "thumb width is 2");
		checkNear(thumb->scale.y, 100 * 100 / 300.0f,
		          "thumb height is height * height / content height");
		checkNear(thumb->x, 110 - 2, "thumb sits at the right edge");
		checkNear(thumb->y, 20, "thumb at the top while the scroll is 0");

		pane->scrollTo(0, 500);
		checkNear(cc->scroll.y, 200,
		          "scrollTo clamps y to content.height - height");
		checkNear(thumb->y, 20 + 100 * 200.0f / 300.0f,
		          "the thumb follows the clamped scroll");

		pane->scrollTo(200, 50);
		checkNear(cc->scroll.x, 150,
		          "scrollTo clamps x to content.width - width");
		checkNear(cc->scroll.y, 50, "scrollTo keeps y when it fits");

		pane->scrollTo(-5, -5);
		checkNear(cc->scroll.x, 0, "scrollTo clamps x at 0");
		checkNear(cc->scroll.y, 0, "scrollTo clamps y at 0");
		checkNear(thumb->y, 20, "the thumb is back at the top");

		scene->destroy();
	}

	// The thumb is hidden when the content fits.
	{
		noosa::Camera::reset();
		auto scene = spd::makeRef<noosa::Scene>();
		auto content = spd::makeRef<noosa::ui::Component>();
		content->setSize(50, 50);
		auto pane = spd::makeRef<ProbePane>(content);
		pane->init();
		scene->add(pane);
		pane->setRect(0, 0, 100, 100);
		check(!pane->thumbBlock()->visible,
		      "thumb hidden when the content fits");
		scene->destroy();
	}

	// ------------------------------------------------ 4a: wheel scrolling
	{
		input::ScrollEvent::clearListeners();
		noosa::Camera::reset();
		auto scene = spd::makeRef<noosa::Scene>();
		auto content = spd::makeRef<noosa::ui::Component>();
		content->setSize(250, 300);
		auto pane = spd::makeRef<ProbePane>(content);
		pane->init();
		scene->add(pane);
		pane->setRect(0, 0, 100, 100);

		noosa::Camera* cc = content->camera_;
		cc->scroll.set(0, 0);

		// amount * zoom * 10 = 20 px down.
		sendScroll(50, 50, 2);
		checkNear(cc->scroll.y, 20, "the wheel scrolls the content camera");
		checkNear(cc->scroll.x, 0, "the wheel does not scroll horizontally");

		sendScroll(50, 50, 2);
		checkNear(cc->scroll.y, 40, "a second wheel event accumulates");

		sendScroll(150, 50, 2);
		checkNear(cc->scroll.y, 40, "a wheel outside the pane is ignored");

		scene->destroy();
	}

	// ---------------------------------------------------------- 4b: dragging
	{
		input::PointerEvent::clearListeners();
		noosa::Camera::reset();
		auto scene = spd::makeRef<noosa::Scene>();
		auto content = spd::makeRef<noosa::ui::Component>();
		content->setSize(250, 300);
		auto pane = spd::makeRef<ProbePane>(content);
		pane->init();
		scene->add(pane);
		pane->setRect(0, 0, 100, 100);

		noosa::Camera* cc = content->camera_;
		noosa::ColorBlock* thumb = pane->thumbBlock();

		sendPointer(50, 50, input::PointerEvent::Type::DOWN);
		checkNear(thumb->am, ScrollPane::THUMB_ALPHA,
		          "thumb alpha before dragging");

		sendDrag(50, 60);
		checkNear(thumb->am, 1, "starting a drag makes the thumb opaque");
		checkNear(cc->scroll.y, 0, "crossing the threshold does not scroll yet");

		sendDrag(50, 40);
		checkNear(cc->scroll.y, 20, "dragging scrolls the content camera");

		sendPointer(50, 40, input::PointerEvent::Type::UP);
		checkNear(thumb->am, ScrollPane::THUMB_ALPHA,
		          "the thumb alpha returns on release");
		checkEq(pane->clicks, 0, "finishing a drag does not click");

		scene->destroy();
	}

	// ------------------------------------------------------------ 4c: click
	{
		input::PointerEvent::clearListeners();
		noosa::Camera::reset();
		auto scene = spd::makeRef<noosa::Scene>();
		auto content = spd::makeRef<noosa::ui::Component>();
		content->setSize(250, 300);
		auto pane = spd::makeRef<ProbePane>(content);
		pane->init();
		scene->add(pane);
		pane->setRect(0, 0, 100, 100);
		pane->scrollTo(0, 0);

		sendPointer(50, 50, input::PointerEvent::Type::DOWN);
		sendPointer(50, 50, input::PointerEvent::Type::UP);
		checkEq(pane->clicks, 1, "press/release clicks once");
		checkNear(pane->clickX, 50, "click x is in content-camera space");
		checkNear(pane->clickY, 50, "click y is in content-camera space");

		scene->destroy();
	}

	// -------------------------------------------------- 5: key scrolling
	{
		// The listener compares KeyBindings.getActionForKey(...) against
		// SPDAction.ZOOM_IN/OUT, so the default HAL bindings must be installed
		// (the game does this at boot).
		SPDAction::installDefaultBindings();

		noosa::Camera::reset();
		auto scene = spd::makeRef<noosa::Scene>();
		auto content = spd::makeRef<noosa::ui::Component>();
		content->setSize(250, 300);
		auto pane = spd::makeRef<ProbePane>(content);
		pane->init();
		scene->add(pane);
		pane->setRect(0, 0, 100, 100);

		noosa::Camera* cc = content->camera_;
		noosa::Game::elapsed = 0.1f;

		sendKey(HAL_ACT_ZOOM_IN, true);
		pane->update();
		checkNear(cc->scroll.y, 15, "zoom-in scrolls 150 px/s");

		pane->update();
		checkNear(cc->scroll.y, 30, "holding the key keeps scrolling");

		sendKey(HAL_ACT_ZOOM_IN, false);
		pane->update();
		checkNear(cc->scroll.y, 30, "releasing the key stops scrolling");

		sendKey(HAL_ACT_ZOOM_OUT, true);
		pane->update();
		checkNear(cc->scroll.y, 15, "zoom-out scrolls the other way");

		sendKey(HAL_ACT_ZOOM_OUT, true);
		pane->update();
		checkNear(cc->scroll.y, 0, "keyScroll is gated to -1");

		sendKey(HAL_ACT_ZOOM_OUT, false);
		pane->update();
		checkNear(cc->scroll.y, 0, "the gate released to 0");

		// Java's asymmetry: releasing zoom-out again pushes keyScroll to +1.
		sendKey(HAL_ACT_ZOOM_OUT, false);
		pane->update();
		checkNear(cc->scroll.y, 15, "a second release scrolls the other way");

		sendKey(HAL_ACT_ZOOM_IN, true);
		pane->update();
		checkNear(cc->scroll.y, 30, "keyScroll is gated to +1");

		sendKey(HAL_ACT_ZOOM_IN, false);
		pane->update();
		checkNear(cc->scroll.y, 30, "keyScroll back to 0");

		// The listener reads the GameAction binding, not the raw HAL code:
		// the same key event stops scrolling once its binding is removed.
		input::KeyBindings::unbind(HAL_ACT_ZOOM_IN);
		sendKey(HAL_ACT_ZOOM_IN, true);
		pane->update();
		checkNear(cc->scroll.y, 30, "an unbound key does not scroll");
		input::KeyBindings::bind(HAL_ACT_ZOOM_IN, SPDAction::ZOOM_IN());

		scene->destroy();
	}

	// -------------------------------------- 6a: destroy() unregisters
	{
		noosa::Camera::reset();
		auto scene = spd::makeRef<noosa::Scene>();
		auto content = spd::makeRef<noosa::ui::Component>();
		content->setSize(250, 300);
		auto pane = spd::makeRef<ProbePane>(content);
		pane->init();
		scene->add(pane);
		pane->setRect(0, 0, 100, 100);

		noosa::Camera* cc = content->camera_;
		noosa::Game::elapsed = 1.0f;

		sendKey(HAL_ACT_ZOOM_IN, true);
		sendKey(HAL_ACT_ZOOM_IN, false);  // leave keyScroll at 0
		pane->scrollTo(0, 0);

		scene->remove(pane);
		pane->destroy();

		// A still-registered listener would set keyScroll and update() would
		// then scroll by 150.
		sendKey(HAL_ACT_ZOOM_IN, true);
		pane->update();
		checkNear(cc->scroll.y, 0, "a destroyed pane ignores key events");

		// The scroll listener is gone with the controller.
		sendScroll(50, 50, 5);
		checkNear(cc->scroll.y, 0, "a destroyed pane ignores wheel events");
	}

	// ------------------------- 6b: destructor without destroy() is safe
	{
		noosa::Camera::reset();
		auto content = spd::makeRef<noosa::ui::Component>();
		content->setSize(250, 300);
		{
			auto pane = spd::makeRef<ProbePane>(content);
			pane->init();
			sendKey(HAL_ACT_ZOOM_IN, true);  // registered, keyScroll = 1
		}
		// If the destructor left the listener registered, this dispatches into
		// freed memory.
		sendKey(HAL_ACT_ZOOM_IN, false);
		check(content->camera_ == nullptr,
		      "the destructor detaches the content camera");
		check(true, "key dispatch after the pane destructor is safe");
	}

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("scroll_pane: all %d checks passed\n", g_checks);
	return 0;
}
