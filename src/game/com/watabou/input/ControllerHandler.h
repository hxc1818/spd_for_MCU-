// SPD C++17 port -- com.watabou.input.ControllerHandler (SPN v4.0.3)
//
// Faithful port of the platform-independent logic of
//   SPD-classes/src/main/java/com/watabou/input/ControllerHandler.java
//
// WHAT THIS IS: gamepad state and mapping. Java implements libGDX's
// ControllerListener and turns button/axis callbacks into KeyEvent and
// PointerEvent objects; this port keeps the same state machine (controller type,
// active flag, stick positions, trigger values, controller-driven pointer) but
// strips the libGDX controller objects.
//
// PORT NOTES
//   * libGDX's Controller/ControllerMapping are replaced by a plain Mapping
//     struct of button/axis indices. A backend fills it in.
//   * KEY CODES: in Java buttonToKey() returns libGDX Input.Keys constants and
//     KeyEvent carries them. In this port KeyEvent.code is already a HAL
//     semantic action (see KeyEvent.h), so controller buttons are named by the
//     port-only `Key` enum instead. buttonDown()/buttonUp()/axisMoved() RETURN
//     the Key (or Key::UNKNOWN); the input bridge maps it to a HAL action. No
//     KeyEvent is queued here because the HAL action for a controller button is
//     a game-level decision.
//   * The controller pointer uses a cursorCaptured() seam: noosa/ui/Cursor is
//     ported and drives it through setCursorCaptured() (Cursor::captureCursor);
//     actually grabbing the OS pointer is the platform TODO Cursor documents.
//   * Vibration is reported unsupported: the HAL has no vibration actuator.
#pragma once

#include <cstdint>

#include "game/com/watabou/utils/PointF.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace input {

class ControllerHandler {
public:
	// Java: public enum ControllerType { XBOX, PLAYSTATION, NINTENDO, OTHER }
	enum class ControllerType {
		XBOX,
		PLAYSTATION,
		NINTENDO,
		OTHER
	};

	// Port-only key names for the controller inputs Java maps to Input.Keys.
	// The order is chosen so the Java range checks in isControllerKey()
	// ([BUTTON_A, BUTTON_MODE] and the D-pad range) stay literal: everything
	// from A through MODE is one range, and the D-pad keys follow it.
	enum class Key {
		UNKNOWN,
		A,
		B,
		X,
		Y,
		L1,
		L2,
		R1,
		R2,
		SELECT,
		START,
		THUMBL,
		THUMBR,
		MODE,
		DPAD_UP,
		DPAD_DOWN,
		DPAD_LEFT,
		DPAD_RIGHT,
		COUNT
	};

	// Stand-in for libGDX ControllerMapping: raw button/axis indices.
	struct Mapping {
		int buttonA = -1;
		int buttonB = -1;
		int buttonX = -1;
		int buttonY = -1;
		int buttonBack = -1;
		int buttonStart = -1;
		int buttonL1 = -1;
		int buttonL2 = -1;
		int buttonR1 = -1;
		int buttonR2 = -1;
		int buttonDpadUp = -1;
		int buttonDpadDown = -1;
		int buttonDpadLeft = -1;
		int buttonDpadRight = -1;
		int buttonLeftStick = -1;
		int buttonRightStick = -1;
		int axisLeftX = -1;
		int axisLeftY = -1;
		int axisRightX = -1;
		int axisRightY = -1;
	};

	// Java statics.
	inline static ControllerType lastUsedType = ControllerType::OTHER;
	inline static bool controllerActive = false;

	// Java: public static final int CONTROLLER_POINTER_ID = 19; large enough to
	// never collide with touch pointer ids (0..).
	static constexpr int CONTROLLER_POINTER_ID = 19;

	// Java: leftStickPosition / rightStickPosition (public static PointF).
	inline static utils::PointF leftStickPosition;
	inline static utils::PointF rightStickPosition;

	// Java: setControllerType(Controller) -- name matching, case-sensitive
	// contains() exactly as Java's String.contains.
	static ControllerType typeForName(const char* controllerName);
	static void setControllerType(const char* controllerName);

	// Java: controllersSupported() / isControllerConnected(). The HAL has no
	// controller enumeration, so the port reports "supported" (the mapping
	// logic is available) and connected only when a backend has marked the
	// handler active.
	static bool controllersSupported();
	static bool isControllerConnected();

	// Java: vibrationSupported() / vibrate(int). The HAL has no actuator.
	static bool vibrationSupported();
	static void vibrate(int millis);

	// Java: connected(Controller) / disconnected(Controller).
	static void connected(const char* controllerName);
	static void disconnected();

	// Java: buttonDown(Controller, int) / buttonUp(Controller, int). Sets the
	// active flag and returns the mapped Key (UNKNOWN when unmapped).
	static Key buttonDown(const Mapping& mapping, int buttonCode);
	static Key buttonUp(const Mapping& mapping, int buttonCode);

	// Java: axisMoved(Controller, int, float). Updates the stick positions and
	// the desktop L2/R2 trigger values; returns L2/R2 on a trigger edge
	// (0 -> 1 or 1 -> 0) and UNKNOWN otherwise.
	static Key axisMoved(const Mapping& mapping, int axisCode, float value,
	                     bool desktop);

	// Java: buttonToKey(Controller, int btnCode).
	static Key buttonToKey(const Mapping& mapping, int buttonCode);

	// Java: icControllerKey(int keyCode) -- the typo is the Java name.
	static bool isControllerKey(Key key);

	// Java: customButtonName(int keyCode). Returns nullptr when there is no
	// custom name (Java returns null), for the given controller type.
	static const char* customButtonName(ControllerType type, Key key);

	// Java: setControllerPointer(boolean active) / controllerPointerActive() /
	// getControllerPointerPos() / updateControllerPointer(PointF, boolean).
	static void setControllerPointer(bool active,
	                                 const utils::PointF& hoverPos);
	static bool controllerPointerActive();
	static utils::PointF getControllerPointerPos();
	static void updateControllerPointer(const utils::PointF& pos,
	                                    bool sendEvent);

	// Port-only: noosa/ui/Cursor would own this flag in Java.
	static void setCursorCaptured(bool captured);

	// Java private L2Trigger/R2Trigger, exposed for tests.
	static float l2Trigger();
	static float r2Trigger();

	// Port-only: restore every static to its initial value (tests).
	static void reset();

private:
	// Java: private static boolean controllerPointerActive = false;
	inline static bool controllerPointerActive_ = false;
	// Java: private static PointF controllerPointerPos;
	inline static utils::PointF controllerPointerPos_;
	// Java: private float L2Trigger = 0f; R2Trigger = 0f;
	inline static float l2Trigger_ = 0.0f;
	inline static float r2Trigger_ = 0.0f;
	// Port-only stand-in for Cursor.isCursorCaptured().
	inline static bool cursorCaptured_ = false;
	// Java: Controllers.getCurrent() != null -- a backend sets this through
	// connected()/disconnected().
	inline static bool connected_ = false;
};

}  // namespace input
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
