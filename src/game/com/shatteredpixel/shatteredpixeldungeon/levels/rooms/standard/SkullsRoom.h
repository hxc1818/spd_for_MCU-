// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.SkullsRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/SkullsRoom.java (65 lines)
//
// WHAT THIS IS: a standard room of nested ellipses -- an empty ellipse, then a
// statue ring, then a wall core -- with each door's corridor cut inward to the
// middle of the room.
//
// DUPLICATION NOTE: at commit 552dd2c a generated SkullsRoom also lives in
// generated_standard_rooms.generated.{h,cpp}. This standalone hand port is the
// one the wave owns; integration must retire the generated copy so exactly one
// definition (and one SPD_REGISTER_CLASS entry) remains. The generated header
// is deliberately NOT included from this header, its .cpp or the test, so no
// translation unit sees both definitions.
#pragma once

#include <array>

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/StandardRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {

class SkullsRoom : public StandardRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
		"SkullsRoom";

	SkullsRoom();

	// Java: @Override public int minWidth()/minHeight() (:31-38)
	int minWidth() const override;
	int minHeight() const override;

	// Java: @Override public float[] sizeCatProbs() (:41-43)
	std::array<float, 3> sizeCatProbs() const override;

	// Java: @Override public void paint(Level level) (:46-64)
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
