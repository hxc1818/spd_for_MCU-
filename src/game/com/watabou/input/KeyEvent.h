// SPD C++17 port -- com.watabou.input.KeyEvent (SPN v4.0.3)
//
// Faithful port of
//   shattered-pixel-dungeon/SPD-classes/src/main/java/com/watabou/input/KeyEvent.java
//
// Key events are queued by the platform layer and dispatched once per frame by
// processKeyEvents(), which is called from Game.update() (via InputHandler).
// Listeners are a stack-mode Signal: the most recently added listener runs
// first and may consume the event (onSignal returns true).
//
// PORT DEVIATION, deliberate: `code` is a HAL semantic action (enum HalAction
// from hal.h, e.g. HAL_ACT_BACK), not a raw libGDX key code. The HAL is the
// keyboard on this platform and already resolves physical keys to semantic
// actions (hal.h: "Semantic actions, mirroring SPDAction"). KeyBindings maps
// those codes to GameActions, exactly where the Java code maps raw keys.
#pragma once

#include "compat/compat.h"
#include "game/com/watabou/utils/Signal.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace input {

class KeyEvent {
public:
	using Listener = utils::Signal<spd::Ref<KeyEvent>>::Listener;

	int code;
	bool pressed;

	KeyEvent(int code, bool pressed) : code(code), pressed(pressed) {}

	static void addKeyListener(const spd::Ref<Listener>& listener);
	static void removeKeyListener(const spd::Ref<Listener>& listener);
	static void clearListeners();

	static void addKeyEvent(const spd::Ref<KeyEvent>& event);
	static void addKeyEvent(int code, bool pressed);
	static void processKeyEvents();
};

}  // namespace input
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
