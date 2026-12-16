// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.
// RuinsExitRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/exit/RuinsExitRoom.java (91 lines) on RuinsRoom.
//
// WHAT THIS IS: the exit flavour of the ruin patch room. It picks a random
// inner cell that is not a wall and holds no mob -- after 30 failed tries it
// settles for any cell with an orthogonal neighbour that is neither wall nor
// REGION_DECO -- then drops the EXIT, clears its 8 neighbours to EMPTY and
// records the REGULAR_EXIT transition. canPlaceCharacter() also excludes the
// exit cell.
//
// CONSTRUCTOR: passes the deferred size-category tag so the
// {2,1,0}-style sizeCatProbs() override below is the table used for
// Java's single draw (StandardRoom.h).
#pragma once

#include <array>

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/RuinsRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {
namespace exit {

class RuinsExitRoom : public RuinsRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit."
		"RuinsExitRoom";

	// See the header's CONSTRUCTOR DEVIATION note.
	RuinsExitRoom();

	// Java: @Override public int minWidth()/minHeight() (:34-42)
	int minWidth() const override;
	int minHeight() const override;

	// Java: @Override public boolean isExit() (:44-47)
	bool isExit() const override;

	// Java: @Override public float[] sizeCatProbs() (:49-52)
	std::array<float, 3> sizeCatProbs() const override;

	// Java: @Override public void paint(Level level) (:54-84)
	void paint(Level& level) override;

	// Java: @Override public boolean canPlaceCharacter(Point p, Level l)
	// (:86-89)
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
