// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.EmptyRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/EmptyRoom.java (39 lines)
//
// WHAT THIS IS: the plainest concrete standard room -- a wall ring, an empty
// interior, and every connected door set REGULAR. Nothing else.
//
// DUPLICATION AT 552dd2c: generated_standard_rooms.generated.{h,cpp} also
// declares/defines EmptyRoom and CircleWallRoom. This standalone file is the
// hand-owned port; integration must retire the generated copies (two
// definitions of the same class cannot be linked into one binary). This file
// never includes the generated header.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/StandardRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {

class EmptyRoom : public StandardRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
		"EmptyRoom";

	// Java: @Override public void paint(Level level) (:31-38)
	void paint(Level& level) override;

	// Registry identity.
	const char* javaClassName() const override;
};

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
