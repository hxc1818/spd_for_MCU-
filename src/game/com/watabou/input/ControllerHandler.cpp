// SPD C++17 port -- com.watabou.input.ControllerHandler. See
// ControllerHandler.h.
#include "game/com/watabou/input/ControllerHandler.h"

#include <string>

#include "compat/compat.h"
#include "game/com/watabou/input/PointerEvent.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace input {

namespace {

// Java String.contains: a plain substring test.
bool contains(const char* text, const char* needle) {
	if (text == nullptr || needle == nullptr) return false;
	return std::string(text).find(needle) != std::string::npos;
}

}  // namespace

ControllerHandler::ControllerType ControllerHandler::typeForName(
    const char* controllerName) {
	// Java checks in this order: Xbox, PS, Nintendo, else OTHER.
	if (contains(controllerName, "Xbox")) return ControllerType::XBOX;
	if (contains(controllerName, "PS")) return ControllerType::PLAYSTATION;
	if (contains(controllerName, "Nintendo")) return ControllerType::NINTENDO;
	return ControllerType::OTHER;
}

void ControllerHandler::setControllerType(const char* controllerName) {
	lastUsedType = typeForName(controllerName);
}

bool ControllerHandler::controllersSupported() {
	// Java returns false only when the libGDX controllers backend failed to
	// initialise. The port's mapping logic always exists and has no native
	// backend to fail, so it reports true (a connected pad is still required
	// for isControllerConnected()).
	return true;
}

bool ControllerHandler::isControllerConnected() {
	return controllersSupported() && connected_;
}

bool ControllerHandler::vibrationSupported() {
	// Java: isControllerConnected() && Controllers.getCurrent().canVibrate().
	// The HAL has no vibration actuator, so this is always false.
	return false;
}

void ControllerHandler::vibrate(int millis) {
	(void)millis;
	// No actuator; see vibrationSupported().
}

void ControllerHandler::connected(const char* controllerName) {
	controllerActive = true;
	connected_ = true;
	setControllerType(controllerName);
}

void ControllerHandler::disconnected() {
	// Java's disconnected() is empty (libGDX drops the Controller object).
	// The port tracks the connection itself, so clear it here.
	connected_ = false;
}

ControllerHandler::Key ControllerHandler::buttonDown(const Mapping& mapping,
                                                     int buttonCode) {
	controllerActive = true;
	// Java queues a KeyEvent; the C++ KeyEvent carries a HAL action, so the
	// caller bridges the returned Key instead.
	return buttonToKey(mapping, buttonCode);
}

ControllerHandler::Key ControllerHandler::buttonUp(const Mapping& mapping,
                                                   int buttonCode) {
	controllerActive = true;
	return buttonToKey(mapping, buttonCode);
}

ControllerHandler::Key ControllerHandler::axisMoved(const Mapping& mapping,
                                                    int axisCode, float value,
                                                    bool desktop) {
	if (axisCode == mapping.axisRightX) {
		rightStickPosition.x = value;
	} else if (axisCode == mapping.axisRightY) {
		rightStickPosition.y = value;
	} else if (axisCode == mapping.axisLeftX) {
		leftStickPosition.x = value;
	} else if (axisCode == mapping.axisLeftY) {
		leftStickPosition.y = value;
	} else if (axisCode == 4 && desktop && l2Trigger_ != value) {
		// L2/R2 triggers on desktop, exactly Java's `value == 1` / `value == 0`.
		Key key = Key::UNKNOWN;
		if (value == 1.0f) {
			key = Key::L2;
			controllerActive = true;
		} else if (value == 0.0f) {
			key = Key::L2;
			controllerActive = true;
		}
		l2Trigger_ = value;
		return key;
	} else if (axisCode == 5 && desktop && r2Trigger_ != value) {
		Key key = Key::UNKNOWN;
		if (value == 1.0f) {
			key = Key::R2;
			controllerActive = true;
		} else if (value == 0.0f) {
			key = Key::R2;
			controllerActive = true;
		}
		r2Trigger_ = value;
		return key;
	}
	return Key::UNKNOWN;
}

ControllerHandler::Key ControllerHandler::buttonToKey(const Mapping& mapping,
                                                      int buttonCode) {
	if (buttonCode == mapping.buttonA) return Key::A;
	if (buttonCode == mapping.buttonB) return Key::B;
	if (buttonCode == mapping.buttonX) return Key::X;
	if (buttonCode == mapping.buttonY) return Key::Y;
	if (buttonCode == mapping.buttonBack) return Key::SELECT;
	if (buttonCode == mapping.buttonStart) return Key::START;

	if (buttonCode == mapping.buttonL1) return Key::L1;
	if (buttonCode == mapping.buttonL2) return Key::L2;
	if (buttonCode == mapping.buttonR1) return Key::R1;
	if (buttonCode == mapping.buttonR2) return Key::R2;

	// Java adds DPAD_KEY_OFFSET to keep the D-pad keys distinct from the arrow
	// keys; the port's enum already has separate D-pad entries.
	if (buttonCode == mapping.buttonDpadUp) return Key::DPAD_UP;
	if (buttonCode == mapping.buttonDpadDown) return Key::DPAD_DOWN;
	if (buttonCode == mapping.buttonDpadLeft) return Key::DPAD_LEFT;
	if (buttonCode == mapping.buttonDpadRight) return Key::DPAD_RIGHT;

	if (buttonCode == mapping.buttonLeftStick) return Key::THUMBL;
	if (buttonCode == mapping.buttonRightStick) return Key::THUMBR;

	return Key::UNKNOWN;
}

bool ControllerHandler::isControllerKey(Key key) {
	// Java: keyCode == 0 (Input.Keys.UNKNOWN) counts as a controller key.
	if (key == Key::UNKNOWN) return true;
	// Java: keyCode in [BUTTON_A, BUTTON_MODE].
	if (key >= Key::A && key <= Key::MODE) return true;
	// Java: keyCode in [DPAD_UP + offset, DPAD_RIGHT + offset].
	if (key >= Key::DPAD_UP && key <= Key::DPAD_RIGHT) return true;
	return false;
}

const char* ControllerHandler::customButtonName(ControllerType type, Key key) {
	if (type == ControllerType::PLAYSTATION) {
		switch (key) {
		case Key::A: return "Cross Button";
		case Key::B: return "Circle Button";
		case Key::X: return "Square Button";
		case Key::Y: return "Triangle Button";
		default: break;
		}
	} else if (type == ControllerType::XBOX) {
		switch (key) {
		case Key::L1: return "Left Bumper";
		case Key::L2: return "Left Trigger";
		case Key::R1: return "Right Bumper";
		case Key::R2: return "Right Trigger";
		default: break;
		}
	}

	switch (key) {
	case Key::DPAD_UP: return "D-Pad Up";
	case Key::DPAD_DOWN: return "D-Pad Down";
	case Key::DPAD_LEFT: return "D-Pad Left";
	case Key::DPAD_RIGHT: return "D-Pad Right";
	default: return nullptr;  // Java returns null
	}
}

void ControllerHandler::setControllerPointer(bool active,
                                             const utils::PointF& hoverPos) {
	if (active) controllerActive = true;
	if (controllerPointerActive_ == active) return;
	controllerPointerActive_ = active;
	if (active) {
		// Java: Gdx.input.setCursorCatched(true);
		//       controllerPointerPos = new PointF(PointerEvent.currentHoverPos());
		controllerPointerPos_ = utils::PointF(hoverPos);
	} else if (!cursorCaptured_) {
		// Java: Gdx.input.setCursorCatched(false);
		//       Gdx.input.setCursorPosition((int)pos.x, (int)pos.y);
		// Warping the OS cursor is a platform action with no HAL entry; the
		// pointer position is kept for the caller that does have one.
	}
}

bool ControllerHandler::controllerPointerActive() {
	return controllerPointerActive_ && !cursorCaptured_;
}

utils::PointF ControllerHandler::getControllerPointerPos() {
	return controllerPointerPos_.clone();
}

void ControllerHandler::updateControllerPointer(const utils::PointF& pos,
                                                bool sendEvent) {
	controllerPointerPos_.set(pos);
	if (sendEvent) {
		controllerActive = true;
		// Java: new PointerEvent((int)x, (int)y, 10_000, HOVER, NONE)
		PointerEvent::addPointerEvent(spd::makeRef<PointerEvent>(
		    static_cast<int>(controllerPointerPos_.x),
		    static_cast<int>(controllerPointerPos_.y), 10'000,
		    PointerEvent::Type::HOVER, PointerEvent::NONE));
	} else {
		PointerEvent::setHoverPos(pos);
	}
}

void ControllerHandler::setCursorCaptured(bool captured) {
	cursorCaptured_ = captured;
}

float ControllerHandler::l2Trigger() { return l2Trigger_; }
float ControllerHandler::r2Trigger() { return r2Trigger_; }

void ControllerHandler::reset() {
	lastUsedType = ControllerType::OTHER;
	controllerActive = false;
	leftStickPosition = utils::PointF();
	rightStickPosition = utils::PointF();
	connected_ = false;
	controllerPointerActive_ = false;
	controllerPointerPos_ = utils::PointF();
	l2Trigger_ = 0.0f;
	r2Trigger_ = 0.0f;
	cursorCaptured_ = false;
}

}  // namespace input
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
