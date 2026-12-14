// SPD C++17 port -- com.watabou.input.GameAction (SPN v4.0.3)
//
// Faithful port of
//   shattered-pixel-dungeon/SPD-classes/src/main/java/com/watabou/input/GameAction.java
//
// Java models actions as an open class hierarchy: `GameAction` instances
// register themselves in a static list, each gets a stable `code`, and SPD's
// SPDAction subclass adds the game's own actions. C++ keeps the same idea with
// a value type holding the code: registerAction() appends to the same kind of
// registry and returns the handle, so later game code can declare SPDAction
// equivalents without touching this class.
//
// The registry is a function-local static (no static-init-order dependency).
#pragma once

#include <cstddef>

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace input {

class GameAction {
public:
	GameAction() = default;
	explicit GameAction(int code) : code_(code) {}

	int code() const { return code_; }
	const char* name() const;

	bool operator==(const GameAction& other) const { return code_ == other.code_; }
	bool operator!=(const GameAction& other) const { return code_ != other.code_; }
	bool operator<(const GameAction& other) const { return code_ < other.code_; }

	static GameAction fromCode(int code);
	static GameAction registerAction(const char* name);

	// Java's predefined actions, in registration order.
	static GameAction none();
	static GameAction back();
	static GameAction leftClick();
	static GameAction rightClick();
	static GameAction middleClick();

	static int totalActions();
	static void resetRegistry();

private:
	int code_ = 0;
};

}  // namespace input
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
