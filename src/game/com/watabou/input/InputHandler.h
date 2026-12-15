// SPD C++17 port -- com.watabou.input.InputHandler (SPN v4.0.3)
//
// Faithful port of the parts that make sense without libGDX:
//   shattered-pixel-dungeon/SPD-classes/src/main/java/com/watabou/input/InputHandler.java
//
// Java is a libGDX InputProcessor: the OS pushes touch/key/scroll callbacks,
// which queue events, and processAllEvents() dispatches them once per frame.
// On this port the OS callbacks are replaced by pollHal(), which reads the
// HAL's per-frame snapshot (hal_input_poll) and queues the same events.
//
// InputProcessor/multiplexer plumbing is libGDX-specific and not ported:
// PointerArea and Scene subscribe directly to PointerEvent/KeyEvent, which is
// where the multiplexer eventually delivered those events anyway.
#pragma once

#include <cstdint>

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace input {

class InputHandler {
public:
	// Java: ControllerHandler.CONTROLLER_POINTER_ID. Controllers are not
	// ported yet; the value is kept so emulated touches have a stable id and
	// never collide with a real pointer id (0 in the HAL).
	static constexpr int CONTROLLER_POINTER_ID = -2;

	InputHandler() = default;

	// Java: public void processAllEvents()
	void processAllEvents();

	// Port-only bridge: read one HAL input snapshot and queue the equivalent
	// KeyEvent/PointerEvent/ScrollEvent objects. Called once per frame from
	// Game.update() before processAllEvents(), standing in for the OS callbacks.
	void pollHal();

	// Java: public void emulateTouch(int id, int button, boolean down)
	void emulateTouch(int id, int button, bool down);

	// Java: public void emulateDrag(int id)
	void emulateDrag(int id);

	// Set by pollHal() when the platform asked to quit; the Game decides.
	bool quitRequested() const { return quitRequested_; }

private:
	uint32_t lastHeld_ = 0;
	int lastPointerX_ = -1;
	int lastPointerY_ = -1;
	bool quitRequested_ = false;
};

}  // namespace input
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
