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
