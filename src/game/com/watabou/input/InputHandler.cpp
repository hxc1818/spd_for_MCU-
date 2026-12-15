// SPD C++17 port -- com.watabou.input.InputHandler. See InputHandler.h.
#include "game/com/watabou/input/InputHandler.h"

#include "compat/compat.h"
#include "hal/hal.h"
#include "game/com/watabou/input/KeyEvent.h"
#include "game/com/watabou/input/PointerEvent.h"
#include "game/com/watabou/input/ScrollEvent.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace input {

void InputHandler::processAllEvents() {
	// Java: PointerEvent.processPointerEvents(); KeyEvent.processKeyEvents();
	//       ScrollEvent.processScrollEvents(); -- pointer, key, scroll order.
	PointerEvent::processPointerEvents();
	KeyEvent::processKeyEvents();
	ScrollEvent::processScrollEvents();
}

void InputHandler::pollHal() {
	HalInputState state{};
	const int rc = hal_input_poll(&state);
	if (rc < 0) return;

	quitRequested_ = state.quit_requested != 0;

	// Key edges, in press order (hal.h guarantees pressed[] is ordered).
	for (int i = 0; i < state.pressed_count && i < 8; i++) {
		KeyEvent::addKeyEvent(static_cast<int>(state.pressed[i]), true);
	}

	// Releases are not enumerated by the HAL, only the held bitmask: synthesise
	// them in bit order so a key held across frames still gets a keyUp.
	const uint32_t released = lastHeld_ & ~state.held;
	for (int action = 1; action < HAL_ACT_COUNT; action++) {
		if (released & (1u << action)) {
			KeyEvent::addKeyEvent(action, false);
		}
	}
	lastHeld_ = state.held;

	// Pointer: the HAL reports one pointer (mouse/finger) with one-frame
	// pressed/released edges, which maps onto PointerEvent DOWN/UP/HOVER.
	// Both edges can be set in one snapshot (a tap inside one frame), so they
	// are queued independently, DOWN first like Java's touchDown/touchUp order.
	const HalPointer& p = state.pointer;
	const bool moved = p.x != lastPointerX_ || p.y != lastPointerY_;
	if (p.pressed) {
		PointerEvent::addPointerEvent(spd::makeRef<PointerEvent>(
		    p.x, p.y, 0, PointerEvent::Type::DOWN, PointerEvent::LEFT));
	}
	if (p.released) {
		PointerEvent::addPointerEvent(spd::makeRef<PointerEvent>(
		    p.x, p.y, 0, PointerEvent::Type::UP, PointerEvent::LEFT));
	}
	if (!p.pressed && !p.released && moved) {
		if (p.down) {
			// Java touchDragged: a DOWN for an existing pointer id, which
			// processPointerEvents turns into a drag.
			PointerEvent::addIfExisting(spd::makeRef<PointerEvent>(
			    p.x, p.y, 0, PointerEvent::Type::DOWN, PointerEvent::LEFT));
		} else {
			PointerEvent::addPointerEvent(spd::makeRef<PointerEvent>(
			    p.x, p.y, -1, PointerEvent::Type::HOVER));
		}
	}

	lastPointerX_ = p.x;
	lastPointerY_ = p.y;

	// Wheel: the HAL latches a one-frame delta. Java's scrolled() callback
	// wraps it in a ScrollEvent at the current hover position.
	if (state.scroll_y != 0.0f) {
		ScrollEvent::addScrollEvent(spd::makeRef<ScrollEvent>(
		    PointerEvent::currentHoverPos(), state.scroll_y));
	}
}

void InputHandler::emulateTouch(int id, int button, bool down) {
	const utils::PointF hoverPos = PointerEvent::currentHoverPos();
	const int px = static_cast<int>(hoverPos.x);
	const int py = static_cast<int>(hoverPos.y);
	PointerEvent::addPointerEvent(spd::makeRef<PointerEvent>(
	    px, py, id, down ? PointerEvent::Type::DOWN : PointerEvent::Type::UP,
	    button));
}

void InputHandler::emulateDrag(int id) {
	const utils::PointF hoverPos = PointerEvent::currentHoverPos();
	PointerEvent::addIfExisting(spd::makeRef<PointerEvent>(
	    static_cast<int>(hoverPos.x), static_cast<int>(hoverPos.y), id,
	    PointerEvent::Type::DOWN));
}

}  // namespace input
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
