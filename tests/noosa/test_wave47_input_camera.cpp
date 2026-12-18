// Wave 47 -- noosa input + camera seam coverage.
//
// WHAT THIS PINS
//  Camera:
//   1. hitTest uses the camera's own screen rectangle when x/y are non-zero.
//   2. zoomTo(value, fx, fy) with a non-zero centerOffset follows the Java
//      formula exactly: the focus adjust is read from the old offset before
//      the offset itself is rescaled by zoom/value.
//   3. panFollow centres on the followed Visual's scaled extent, and
//      setFollowDeadzone suppresses panning while the target stays inside the
//      dead zone (the dead-zone half-width is subtracted from the pan delta).
//   4. Camera::updateAll only updates cameras that are exists && active, and
//      a removed camera is no longer updated.
//   5. shake() damps by remainingTime/duration and lands exactly on zero
//      once the duration has elapsed; worldToScreen and renderTransform
//      include the same shake.
//   6. updateMatrix writes the Java matrix[] entries from zoom/scroll/x/y.
//  Input:
//   7. pollHal reports quit_requested once and clears it on the next poll.
//   8. pollHal turns a one-frame tap (pressed and released in one snapshot)
//      into DOWN then UP, in that order.
//   9. A key held across frames produces no keyDown (no edge) but a keyUp on
//      release; several presses in one snapshot keep press order.
//  10. Pointer movement without button edges becomes a HOVER event that
//      updates currentHoverPos; a wheel delta becomes one ScrollEvent at that
//      hover position and is latched exactly once.
//  11. emulateTouch queues DOWN/UP at the hover position with the given
//      id/button; emulateDrag only queues for an already-active pointer (and
//      then dispatches the null drag signal).
//
// No display is needed: the headless HAL stub provides the input snapshot and
// the Camera/input classes are pure logic.

#include <cmath>
#include <cstdio>
#include <utility>
#include <vector>

#include "hal/hal.h"
#include "hal_stub.h"

#include "game/com/watabou/input/InputHandler.h"
#include "game/com/watabou/input/KeyEvent.h"
#include "game/com/watabou/input/PointerEvent.h"
#include "game/com/watabou/input/ScrollEvent.h"
#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Visual.h"
#include "game/com/watabou/utils/Random.h"

using namespace spd::game::com::watabou;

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
	if (std::fabs(got - want) > 1e-4f) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what, got, want);
		++g_failures;
	}
}

// Records every pointer event; a null event is the drag signal.
class PtrProbe : public input::PointerEvent::Listener {
public:
	struct Seen {
		bool drag = false;
		int id = 0;
		int type = 0;
		int button = 0;
		float x = 0;
		float y = 0;
	};

	std::vector<Seen> seen;

	bool onSignal(const spd::Ref<input::PointerEvent>& event) override {
		Seen s;
		if (!event) {
			s.drag = true;
		} else {
			s.id = event->id;
			s.type = static_cast<int>(event->type);
			s.button = event->button;
			s.x = event->current.x;
			s.y = event->current.y;
		}
		seen.push_back(s);
		return false;
	}
};

class KeyProbe : public input::KeyEvent::Listener {
public:
	std::vector<std::pair<int, bool>> seen;

	bool onSignal(const spd::Ref<input::KeyEvent>& event) override {
		if (event) seen.emplace_back(event->code, event->pressed);
		return false;
	}
};

class ScrollProbe : public input::ScrollEvent::Listener {
public:
	std::vector<std::pair<utils::PointF, float>> seen;

	bool onSignal(const spd::Ref<input::ScrollEvent>& event) override {
		if (event) seen.emplace_back(event->pos, event->amount);
		return false;
	}
};

}  // namespace

int main() {
	noosa::Game::width = 480;
	noosa::Game::height = 320;
	noosa::Game::elapsed = 0.0f;

	// ============================================================ Camera 1
	{
		noosa::Camera cam(5, 7, 100, 50, 1.0f);
		check(cam.hitTest(5, 7), "hitTest: top-left corner inside");
		check(cam.hitTest(104, 56), "hitTest: bottom-right pixel inside");
		check(!cam.hitTest(105, 56), "hitTest: right edge exclusive");
		check(!cam.hitTest(104, 57), "hitTest: bottom edge exclusive");
		check(!cam.hitTest(4, 7), "hitTest: left of the camera");
		check(!cam.hitTest(5, 6), "hitTest: above the camera");
	}

	// ============================================================ Camera 2
	{
		auto cam = noosa::Camera::createFullscreen(1.0f);
		noosa::Camera::reset(cam);
		cam->setCenterOffset(10, 20);  // scroll starts at (10, 20)

		cam->zoomTo(2.0f, 240, 160);
		checkEq(cam->width, 240, "zoomTo: width = screenWidth / zoom");
		checkEq(cam->height, 160, "zoomTo: height = screenHeight / zoom");
		checkNear(cam->centerOffset.x, 5, "zoomTo: centerOffset rescaled by zoom/value");
		checkNear(cam->centerOffset.y, 10, "zoomTo: centerOffset rescaled (y)");
		// Java: snapTo(fx - oldOffset.x, fy - oldOffset.y) after the rescale,
		// then scroll = focus - size/2 + newOffset.
		checkNear(cam->scroll.x, (240 - 10) - 120 + 5, "zoomTo: scroll x");
		checkNear(cam->scroll.y, (160 - 20) - 80 + 10, "zoomTo: scroll y");
	}

	// ============================================================ Camera 3
	{
		auto cam = noosa::Camera::createFullscreen(1.0f);
		noosa::Camera::reset(cam);
		cam->snapTo(0, 0);  // scroll = (-240, -160)

		auto target = spd::makeRef<noosa::Visual>(100, 60, 40, 20);  // centre (120, 70)
		cam->panFollow(target, 1.0f);
		check(cam->followTarget() == target.get(), "panFollow stores the target");

		noosa::Game::elapsed = 1.0f;
		cam->update();
		checkNear(cam->scroll.x, -120, "panFollow centres x in one full step");
		checkNear(cam->scroll.y, -90, "panFollow centres y in one full step");

		// Move the target: no dead zone, so the camera follows it exactly.
		target->x = 200;
		target->y = 140;  // centre (220, 150)
		cam->update();
		checkNear(cam->scroll.x, -20, "panFollow keeps following x");
		checkNear(cam->scroll.y, -10, "panFollow keeps following y");

		// 100% dead zone: a target within half a screen of the centre does
		// not pan at all.
		cam->setFollowDeadzone(1.0f);
		target->x = 300;  // centre 320, camera centre 220, delta 100 < 240
		cam->update();
		checkNear(cam->scroll.x, -20, "deadzone: inside the zone does not pan");

		// Outside the zone the delta is reduced by the dead-zone half-width.
		target->x = 500;  // centre 520, delta 300, minus deadX 240 -> 60
		cam->update();
		checkNear(cam->scroll.x, 40, "deadzone: pan delta has the half-width removed");
	}

	// ============================================================ Camera 4
	{
		auto cam = noosa::Camera::createFullscreen(1.0f);
		noosa::Camera::reset(cam);
		cam->snapTo(0, 0);  // scroll = (-240, -160)
		cam->panTo(utils::PointF(100, 100), 1.0f);
		noosa::Game::elapsed = 1.0f;

		cam->active = false;
		noosa::Camera::updateAll();
		checkNear(cam->scroll.x, -240, "updateAll: inactive camera is skipped");

		cam->active = true;
		noosa::Camera::updateAll();
		checkNear(cam->scroll.x, -140, "updateAll: active camera pans");
		checkNear(cam->scroll.y, -60, "updateAll: active camera pans (y)");

		cam->exists = false;
		cam->panTo(utils::PointF(300, 300), 1.0f);
		noosa::Camera::updateAll();
		checkNear(cam->scroll.x, -140, "updateAll: non-existing camera is skipped");

		cam->exists = true;
		noosa::Camera::remove(cam);
		cam->panTo(utils::PointF(300, 300), 1.0f);
		noosa::Camera::updateAll();
		checkNear(cam->scroll.x, -140, "updateAll: removed camera is skipped");
	}

	// ============================================================ Camera 5
	{
		auto cam = noosa::Camera::createFullscreen(1.0f);
		noosa::Camera::reset(cam);
		cam->shake(10.0f, 1.0f);

		noosa::Game::elapsed = 0.25f;
		cam->update();
		// Remaining time 0.75 of 1.0 -> damping 0.75, and Random.Float is
		// half-open on [-magnitude, magnitude).
		check(std::fabs(cam->shakeX()) < 7.5f, "shake x is damped by remaining/duration");
		check(std::fabs(cam->shakeY()) < 7.5f, "shake y is damped by remaining/duration");

		// worldToScreen and renderTransform must agree, shake included.
		const utils::PointF ws = cam->worldToScreen(123, 45);
		const noosa::Transform2D t = cam->renderTransform();
		float tx = 0, ty = 0;
		t.transformPoint(123, 45, tx, ty);
		checkNear(ws.x, tx, "worldToScreen x == renderTransform x with shake");
		checkNear(ws.y, ty, "worldToScreen y == renderTransform y with shake");

		noosa::Game::elapsed = 1.0f;  // past the duration
		cam->update();
		check(cam->shakeX() == 0.0f, "shake x is exactly zero after the duration");
		check(cam->shakeY() == 0.0f, "shake y is exactly zero after the duration");
	}

	// ============================================================ Camera 6
	{
		auto cam = noosa::Camera::createFullscreen(1.0f);
		noosa::Camera::reset(cam);  // sets invW2/invH2 from Game 480x320
		cam->x = 3;
		cam->y = 5;
		cam->scroll.set(7, 9);
		noosa::Game::elapsed = 0.0f;
		cam->update();

		const float invW2 = 2.0f / 480.0f;
		const float invH2 = 2.0f / 320.0f;
		checkNear(cam->matrix[0], cam->zoom * invW2, "matrix[0] = zoom * invW2");
		checkNear(cam->matrix[5], -cam->zoom * invH2, "matrix[5] = -zoom * invH2");
		checkNear(cam->matrix[12], -1.0f + 3.0f * invW2 - 7.0f * cam->matrix[0],
		          "matrix[12] = -1 + x*invW2 - scroll.x*matrix[0]");
		checkNear(cam->matrix[13], 1.0f - 5.0f * invH2 - 9.0f * cam->matrix[5],
		          "matrix[13] = +1 - y*invH2 - scroll.y*matrix[5]");
	}

	// ============================================================= Input 7
	{
		input::InputHandler ih;
		hal_stub_reset_input();
		hal_stub_request_quit();
		ih.pollHal();
		check(ih.quitRequested(), "pollHal reports a quit request");
		ih.pollHal();
		check(!ih.quitRequested(), "quit request is latched once and cleared");
	}

	// ============================================================= Input 8
	{
		input::InputHandler ih;
		hal_stub_reset_input();
		auto probe = spd::makeRef<PtrProbe>();
		input::PointerEvent::addPointerListener(probe);

		// Both edges in one snapshot: a tap that starts and ends in one frame.
		hal_input_push_pointer(5, 6, 0, 1, 1);
		ih.pollHal();
		ih.processAllEvents();

		check(probe->seen.size() == 2, "one-frame tap queues DOWN then UP");
		if (probe->seen.size() == 2) {
			check(probe->seen[0].type ==
			          static_cast<int>(input::PointerEvent::Type::DOWN),
			      "tap: DOWN first");
			check(probe->seen[1].type ==
			          static_cast<int>(input::PointerEvent::Type::UP),
			      "tap: UP second");
			checkEq(probe->seen[0].id, 0, "tap: pointer id 0");
			checkNear(probe->seen[0].x, 5, "tap: down x");
			checkNear(probe->seen[0].y, 6, "tap: down y");
			checkNear(probe->seen[1].x, 5, "tap: up x");
		}

		input::PointerEvent::removePointerListener(probe);
	}

	// ============================================================= Input 9
	{
		input::InputHandler ih;
		auto probe = spd::makeRef<KeyProbe>();
		input::KeyEvent::addKeyListener(probe);

		hal_stub_reset_input();
		hal_stub_set_held(HAL_ACT_N, 1);
		ih.pollHal();
		input::KeyEvent::processKeyEvents();
		check(probe->seen.empty(), "a held key with no edge emits no key event");

		hal_stub_set_held(HAL_ACT_N, 0);
		ih.pollHal();
		input::KeyEvent::processKeyEvents();
		check(probe->seen.size() == 1, "releasing the held key emits one event");
		if (probe->seen.size() == 1) {
			checkEq(probe->seen[0].first, HAL_ACT_N, "release code");
			check(!probe->seen[0].second, "release is a key-up");
		}

		probe->seen.clear();
		hal_stub_tap(HAL_ACT_E);
		hal_stub_tap(HAL_ACT_W);
		ih.pollHal();
		input::KeyEvent::processKeyEvents();
		check(probe->seen.size() == 2, "two presses in one snapshot");
		if (probe->seen.size() == 2) {
			checkEq(probe->seen[0].first, HAL_ACT_E, "press order preserved (E)");
			checkEq(probe->seen[1].first, HAL_ACT_W, "press order preserved (W)");
			check(probe->seen[0].second && probe->seen[1].second,
			      "both are key-down");
		}

		input::KeyEvent::removeKeyListener(probe);
	}

	// ============================================================ Input 10
	{
		input::InputHandler ih;
		auto ptr = spd::makeRef<PtrProbe>();
		auto scroll = spd::makeRef<ScrollProbe>();
		input::PointerEvent::addPointerListener(ptr);
		input::ScrollEvent::addScrollListener(scroll);

		hal_stub_reset_input();
		hal_stub_set_pointer(20, 30, 0);  // first sighting: a move from (-1,-1)
		ih.pollHal();
		ih.processAllEvents();
		check(ptr->seen.size() == 1, "pointer move without edges is one event");
		if (ptr->seen.size() == 1) {
			check(ptr->seen[0].type ==
			          static_cast<int>(input::PointerEvent::Type::HOVER),
			      "pointer move without edges is HOVER");
		}
		{
			const utils::PointF hp = input::PointerEvent::currentHoverPos();
			checkNear(hp.x, 20, "hover position x follows the pointer");
			checkNear(hp.y, 30, "hover position y follows the pointer");
		}

		ih.pollHal();
		ih.processAllEvents();
		check(ptr->seen.size() == 1, "no event without a move or an edge");

		hal_stub_scroll(0, 2.5f);
		ih.pollHal();
		ih.processAllEvents();
		check(scroll->seen.size() == 1, "wheel delta becomes one scroll event");
		if (scroll->seen.size() == 1) {
			checkNear(scroll->seen[0].first.x, 20, "scroll event uses hover x");
			checkNear(scroll->seen[0].first.y, 30, "scroll event uses hover y");
			checkNear(scroll->seen[0].second, 2.5f, "scroll amount");
		}

		ih.pollHal();
		ih.processAllEvents();
		check(scroll->seen.size() == 1, "wheel delta is latched exactly once");

		input::PointerEvent::removePointerListener(ptr);
		input::ScrollEvent::removeScrollListener(scroll);
	}

	// ============================================================ Input 11
	{
		input::InputHandler ih;
		auto probe = spd::makeRef<PtrProbe>();
		input::PointerEvent::addPointerListener(probe);
		input::PointerEvent::setHoverPos(utils::PointF(33, 44));

		ih.emulateDrag(7);  // no active pointer 7
		ih.processAllEvents();
		check(probe->seen.empty(), "emulateDrag without an active pointer is dropped");

		ih.emulateTouch(7, input::PointerEvent::RIGHT, true);
		ih.processAllEvents();
		check(probe->seen.size() == 1, "emulateTouch(down) queues one event");
		if (probe->seen.size() == 1) {
			checkEq(probe->seen[0].id, 7, "emulated id");
			checkEq(probe->seen[0].button, input::PointerEvent::RIGHT,
			        "emulated button");
			check(probe->seen[0].type ==
			          static_cast<int>(input::PointerEvent::Type::DOWN),
			      "emulated down");
			checkNear(probe->seen[0].x, 33, "emulated down uses hover x");
			checkNear(probe->seen[0].y, 44, "emulated down uses hover y");
		}

		probe->seen.clear();
		ih.emulateDrag(7);
		ih.processAllEvents();
		check(probe->seen.size() == 1 && probe->seen[0].drag,
		      "emulateDrag for an active pointer sends the drag signal");

		probe->seen.clear();
		ih.emulateTouch(7, input::PointerEvent::RIGHT, false);
		ih.processAllEvents();
		check(probe->seen.size() == 1, "emulateTouch(up) queues one event");
		if (probe->seen.size() == 1) {
			check(probe->seen[0].type ==
			          static_cast<int>(input::PointerEvent::Type::UP),
			      "emulated up");
			checkEq(probe->seen[0].id, 7, "emulated up id");
		}

		input::PointerEvent::removePointerListener(probe);
	}

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave47 input/camera: all %d checks passed\n", g_checks);
	return 0;
}
