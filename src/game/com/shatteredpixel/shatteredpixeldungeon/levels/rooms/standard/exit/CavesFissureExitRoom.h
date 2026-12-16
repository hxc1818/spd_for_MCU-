// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.
// CavesFissureExitRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/exit/CavesFissureExitRoom.java (73 lines) on CavesFissureRoom.
//
// WHAT THIS IS: the exit flavour of the caves fissure arena. It picks a random
// inner cell that is neither chasm nor special floor and holds no mob, turns
// the chasm orthogonal neighbours of that cell back into EMPTY floor, drops
// the EXIT and records the REGULAR_EXIT transition. canPlaceCharacter() also
// excludes the exit cell.
//
// CONSTRUCTOR: passes the deferred size-category tag so the
// {2,1,0}-style sizeCatProbs() override below is the table used for
// Java's single draw (StandardRoom.h).
#pragma once

#include <array>

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/CavesFissureRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {
namespace exit {

class CavesFissureExitRoom : public CavesFissureRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit."
		"CavesFissureExitRoom";

	// See the header's CONSTRUCTOR DEVIATION note.
	CavesFissureExitRoom();

	// Java: @Override public float[] sizeCatProbs() (:34-37)
	std::array<float, 3> sizeCatProbs() const override;

	// Java: @Override public boolean isExit() (:39-42)
	bool isExit() const override;

	// Java: @Override public void paint(Level level) (:44-66)
	void paint(Level& level) override;

	// Java: @Override public boolean canPlaceCharacter(Point p, Level l)
	// (:68-71)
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
