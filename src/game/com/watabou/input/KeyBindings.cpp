// SPD C++17 port -- com.watabou.input.KeyBindings. See KeyBindings.h.
#include "game/com/watabou/input/KeyBindings.h"

#include "hal/hal.h"
#include "game/com/watabou/input/KeyEvent.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace input {

namespace {

std::map<int, GameAction>& bindings() {
	static std::map<int, GameAction> m;
	static bool seeded = false;
	if (!seeded) {
		seeded = true;
		// The HAL's BACK action is semantically the BACK action; SPD would
		// register this in its keymap once SPDAction is ported.
		m[HAL_ACT_BACK] = GameAction::back();
	}
	return m;
}

std::map<int, GameAction>& hardBindings() {
	static std::map<int, GameAction> m;
	return m;
}

}  // namespace

void KeyBindings::bind(int keyCode, GameAction action) {
	bindings()[keyCode] = action;
}

void KeyBindings::unbind(int keyCode) {
	bindings().erase(keyCode);
}

void KeyBindings::addHardBinding(int keyCode, GameAction action) {
	hardBindings()[keyCode] = action;
}

void KeyBindings::clearBindings() {
	bindings().clear();
	hardBindings().clear();
}

bool KeyBindings::isKeyBound(int keyCode) {
	if (keyCode < 0) return false;
	if (bindingKey) return true;
	return bindings().count(keyCode) != 0 ||
	       hardBindings().count(keyCode) != 0;
}

GameAction KeyBindings::getActionForKey(const KeyEvent& event) {
	auto it = bindings().find(event.code);
	if (it != bindings().end()) return it->second;
	auto hit = hardBindings().find(event.code);
	if (hit != hardBindings().end()) return hit->second;
	return GameAction::none();
}

int KeyBindings::getFirstKeyForAction(GameAction action, bool preferController) {
	(void)preferController;  // controller bindings not ported
	for (const auto& entry : bindings()) {
		if (entry.second == action) return entry.first;
	}
	return 0;
}

// Java: public static String getKeyName( int keyCode ). The port's key codes
// are HalAction values, so the names are the PC HAL's default keys for each
// action (the first key in sdl_hal.cpp's action_for_key): W/A/S/D for
// movement, Space for wait, 1-6 for quickslots, and the letter keys for the
// remaining actions. Controller names are not ported (no controller input).
std::string KeyBindings::getKeyName(int keyCode) {
	switch (keyCode) {
	case HAL_ACT_NONE:
		return "None";
	// movement
	case HAL_ACT_N:
		return "W";
	case HAL_ACT_S:
		return "S";
	case HAL_ACT_E:
		return "D";
	case HAL_ACT_W:
		return "A";
	case HAL_ACT_NW:
		return "NW";
	case HAL_ACT_NE:
		return "NE";
	case HAL_ACT_SW:
		return "SW";
	case HAL_ACT_SE:
		return "SE";
	case HAL_ACT_WAIT_OR_PICKUP:
		return "Space";
	// inventory & quickslots
	case HAL_ACT_INVENTORY:
		return "I";
	case HAL_ACT_QUICKSLOT_1:
		return "1";
	case HAL_ACT_QUICKSLOT_2:
		return "2";
	case HAL_ACT_QUICKSLOT_3:
		return "3";
	case HAL_ACT_QUICKSLOT_4:
		return "4";
	case HAL_ACT_QUICKSLOT_5:
		return "5";
	case HAL_ACT_QUICKSLOT_6:
		return "6";
	// inspect / rest
	case HAL_ACT_EXAMINE:
		return "E";
	case HAL_ACT_REST:
		return "R";
	// UI navigation
	case HAL_ACT_BACK:
		return "Esc";
	case HAL_ACT_CONFIRM:
		return "Enter";
	case HAL_ACT_CONFIRM_ALT:
		return "Shift+Enter";
	case HAL_ACT_CYCLE:
		return "Tab";
	case HAL_ACT_ZOOM_IN:
		return "Z";
	case HAL_ACT_ZOOM_OUT:
		return "X";
	case HAL_ACT_HERO_INFO:
		return "H";
	case HAL_ACT_JOURNAL:
		return "J";
	case HAL_ACT_MENU:
		return "M";
	// auto-target tags
	case HAL_ACT_TAG_ATTACK:
		return "Attack Tag";
	case HAL_ACT_TAG_ACTION:
		return "Action Tag";
	case HAL_ACT_TAG_LOOT:
		return "Loot Tag";
	case HAL_ACT_TAG_RESUME:
		return "Resume Tag";
	}
	return "None";
}

const std::map<int, GameAction>& KeyBindings::getAllBindings() {
	return bindings();
}

const std::map<int, GameAction>& KeyBindings::getAllHardBindings() {
	return hardBindings();
}

}  // namespace input
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
