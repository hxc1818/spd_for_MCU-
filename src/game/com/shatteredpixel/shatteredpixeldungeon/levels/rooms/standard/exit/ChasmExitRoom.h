// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.
// ChasmExitRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/exit/ChasmExitRoom.java (91 lines) on ChasmRoom.
//
// WHAT THIS IS: the exit flavour of the chasm patch room. It picks a random
// inner cell that is not a chasm and holds no mob -- after 30 failed tries it
// settles for any cell with a non-chasm orthogonal neighbour -- then drops the
// EXIT, clears its 8 neighbours to EMPTY and records the REGULAR_EXIT
// transition. canPlaceCharacter() also excludes the exit cell.
//
// CONSTRUCTOR: passes the deferred size-category tag so the
// {2,1,0}-style sizeCatProbs() override below is the table used for
// Java's single draw (StandardRoom.h).
#pragma once

#include <array>

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/ChasmRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {
namespace exit {

class ChasmExitRoom : public ChasmRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit."
		"ChasmExitRoom";

	// See the header's CONSTRUCTOR DEVIATION note.
	ChasmExitRoom();

	// Java: @Override public int minHeight()/minWidth() (:34-42)
	int minHeight() const override;
	int minWidth() const override;

	// Java: @Override public float[] sizeCatProbs() (:44-47)
	std::array<float, 3> sizeCatProbs() const override;

	// Java: @Override public boolean isExit() (:49-52)
	bool isExit() const override;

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
