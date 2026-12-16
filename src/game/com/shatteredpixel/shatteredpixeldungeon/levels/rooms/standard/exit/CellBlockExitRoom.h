// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.
// CellBlockExitRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/exit/CellBlockExitRoom.java (76 lines) on CellBlockRoom.
//
// WHAT THIS IS: the exit flavour of the prison cell block. It keeps drawing a
// random inner point until it lands on a cell floor (EMPTY_SP) that has no
// DOOR in its 8 neighbours, turns that cell into the EXIT and records the
// REGULAR_EXIT transition. canPlaceCharacter() also excludes the exit cell.
//
// CONSTRUCTOR: passes the deferred size-category tag so the
// {2,1,0}-style sizeCatProbs() override below is the table used for
// Java's single draw (StandardRoom.h).
#pragma once

#include <array>

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/CellBlockRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {
namespace exit {

class CellBlockExitRoom : public CellBlockRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit."
		"CellBlockExitRoom";

	// See the header's CONSTRUCTOR DEVIATION note.
	CellBlockExitRoom();

	// Java: @Override public float[] sizeCatProbs() (:34-37)
	std::array<float, 3> sizeCatProbs() const override;

	// Java: @Override public boolean isExit() (:39-42)
	bool isExit() const override;

	// Java: @Override public void paint(Level level) (:44-69)
	void paint(Level& level) override;

	// Java: @Override public boolean canPlaceCharacter(Point p, Level l)
	// (:71-74)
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
