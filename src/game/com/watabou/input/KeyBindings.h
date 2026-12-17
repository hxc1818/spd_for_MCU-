// SPD C++17 port -- com.watabou.input.KeyBindings (SPN v4.0.3)
//
// Faithful port of the parts SPD uses on this platform:
//   shattered-pixel-dungeon/SPD-classes/src/main/java/com/watabou/input/KeyBindings.java
//
// Java keeps three LinkedHashMaps (keyboard bindings, controller bindings,
// hard bindings) keyed by raw libGDX key code. On the PC port the HAL already
// delivers semantic actions (hal.h, enum HalAction), so a "key code" here is a
// HalAction value. Controller bindings are not ported (no controller input in
// hal.h yet); the hard-binding map exists so later game code can register
// non-configurable shortcuts.
//
// Map ordering note: std::map is sorted by code, while Java's LinkedHashMap
// keeps insertion order. Only getAllBindings()/iteration observes that; every
// lookup used by the game is order-independent.
#pragma once

#include <map>
#include <string>

#include "game/com/watabou/input/GameAction.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace input {

class KeyEvent;

class KeyBindings {
public:
	// Java: public static boolean bindingKey;
	inline static bool bindingKey = false;

	static void bind(int keyCode, GameAction action);
	static void unbind(int keyCode);
	static void addHardBinding(int keyCode, GameAction action);
	static void clearBindings();

	static bool isKeyBound(int keyCode);
	static GameAction getActionForKey(const KeyEvent& event);
	static int getFirstKeyForAction(GameAction action, bool preferController);

	// Java: public static String getKeyName( int keyCode ). Java maps libGDX
	// key codes; this port's "key code" is a HalAction value (see above), so
	// the names mirror the PC HAL's key mapping (src/hal/pc_sdl2/sdl_hal.cpp,
	// action_for_key): the first key listed there for each action.
	static std::string getKeyName(int keyCode);

	static const std::map<int, GameAction>& getAllBindings();
	static const std::map<int, GameAction>& getAllHardBindings();
};

}  // namespace input
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
