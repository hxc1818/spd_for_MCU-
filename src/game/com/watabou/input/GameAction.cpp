// SPD C++17 port -- com.watabou.input.GameAction. See GameAction.h.
#include "game/com/watabou/input/GameAction.h"

#include <string>
#include <vector>

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace input {

namespace {

struct ActionRegistry {
	std::vector<std::string> names;
	ActionRegistry() {
		// Java's static initialiser registers NONE first; BACK and the click
		// actions are declared after it in source order.
		names.push_back("none");
		names.push_back("back");
		names.push_back("left_click");
		names.push_back("right_click");
		names.push_back("middle_click");
	}
};

ActionRegistry& registry() {
	static ActionRegistry r;
	return r;
}

}  // namespace

const char* GameAction::name() const {
	const std::vector<std::string>& names = registry().names;
	if (code_ < 0 || static_cast<size_t>(code_) >= names.size()) return "invalid";
	return names[static_cast<size_t>(code_)].c_str();
}

GameAction GameAction::fromCode(int code) {
	const std::vector<std::string>& names = registry().names;
	if (code < 0 || static_cast<size_t>(code) >= names.size()) return GameAction(0);
	return GameAction(code);
}

GameAction GameAction::registerAction(const char* name) {
	std::vector<std::string>& names = registry().names;
	names.push_back(name ? name : "");
	return GameAction(static_cast<int>(names.size()) - 1);
}

GameAction GameAction::none()        { return GameAction(0); }
GameAction GameAction::back()        { return GameAction(1); }
GameAction GameAction::leftClick()   { return GameAction(2); }
GameAction GameAction::rightClick()  { return GameAction(3); }
GameAction GameAction::middleClick() { return GameAction(4); }

int GameAction::totalActions() {
	return static_cast<int>(registry().names.size());
}

void GameAction::resetRegistry() {
	registry().names.clear();
	registry().names.push_back("none");
	registry().names.push_back("back");
	registry().names.push_back("left_click");
	registry().names.push_back("right_click");
	registry().names.push_back("middle_click");
}

}  // namespace input
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
