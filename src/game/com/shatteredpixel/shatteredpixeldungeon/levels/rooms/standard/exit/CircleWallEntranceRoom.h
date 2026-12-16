// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.
// CircleWallEntranceRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/exit/CircleWallEntranceRoom.java (86 lines) on CircleWallRoom.
//
// WHAT THIS IS: the ENTRANCE flavour of the circular wall arena -- it lives in
// the exit package in Java, but isEntrance() is true and it paints an ENTRANCE
// with a REGULAR_ENTRANCE transition. After the base paint it opens every ring
// cell that has a wall two steps out, sets the ENTRANCE at the centre, then
// carves a random straight corridor from the centre outwards until it reaches
// non-wall floor.
//
// CONSTRUCTOR: passes the deferred size-category tag so the
// {2,1,0}-style sizeCatProbs() override below is the table used for
// Java's single draw (StandardRoom.h).
#pragma once

#include <array>

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/CircleWallRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {
namespace exit {

class CircleWallEntranceRoom : public CircleWallRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit."
		"CircleWallEntranceRoom";

	// See the header's CONSTRUCTOR DEVIATION note.
	CircleWallEntranceRoom();

	// Java: @Override public int minWidth()/minHeight() (:36-43)
	int minWidth() const override;
	int minHeight() const override;

	// Java: @Override public float[] sizeCatProbs() (:46-48)
	std::array<float, 3> sizeCatProbs() const override;

	// Java: @Override public boolean isEntrance() (:51-53)
	bool isEntrance() const override;

	// Java: @Override public void paint(Level level) (:56-85)
	void paint(Level& level) override;

	// Registry identity.
	const char* javaClassName() const override;
};

}  // namespace exit
}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
