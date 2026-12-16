// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.
// CircleWallExitRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/exit/CircleWallExitRoom.java (92 lines) on CircleWallRoom.
//
// WHAT THIS IS: the exit flavour of the circular wall arena. After the base
// paint it opens every ring cell that has a wall two steps out, drops the EXIT
// at the centre, records the REGULAR_EXIT transition, then carves a random
// straight corridor from the centre outwards until it reaches non-wall floor.
// canPlaceCharacter() also excludes the exit cell.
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

class CircleWallExitRoom : public CircleWallRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit."
		"CircleWallExitRoom";

	// See the header's CONSTRUCTOR DEVIATION note.
	CircleWallExitRoom();

	// Java: @Override public int minWidth()/minHeight() (:36-43)
	int minWidth() const override;
	int minHeight() const override;

	// Java: @Override public float[] sizeCatProbs() (:46-48)
	std::array<float, 3> sizeCatProbs() const override;

	// Java: @Override public boolean isExit() (:51-53)
	bool isExit() const override;

	// Java: @Override public void paint(Level level) (:56-85)
	void paint(Level& level) override;

	// Java: @Override public boolean canPlaceCharacter(Point p, Level l)
	// (:88-90)
	bool canPlaceCharacter(const spd::game::com::watabou::utils::Point& p,
	                       Level& l) const override;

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
