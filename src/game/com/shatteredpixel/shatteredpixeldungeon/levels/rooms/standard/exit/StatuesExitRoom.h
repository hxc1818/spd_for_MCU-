// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.
// StatuesExitRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/exit/StatuesExitRoom.java (100 lines) on StatuesRoom.
//
// WHAT THIS IS: the exit flavour of the statue block room. For rooms at least
// 11 wide or tall it puts the EXIT on the centre block, paints the surrounding
// 3x3 (grown to 4x4 on an even axis) with EMPTY_DECO except where a statue
// stands, and registers a carpet over it. Smaller rooms already got an EXIT
// from the base paint when they are a single block, so it just finds that
// cell. Either way it re-stamps the EXIT and records the REGULAR_EXIT
// transition. canPlaceCharacter() also excludes the exit cell.
//
// CARPET DEPENDENCY: Java also builds a Carpet CustomTilemap and adds it at
// index 0 of level.customTiles. tiles/custom/Carpet is not ported; it is
// purely visual and consumes no RNG, so only the terrain writes are ported
// (documented at the site).
//
// CONSTRUCTOR: passes the deferred size-category tag so the
// {2,1,0}-style sizeCatProbs() override below is the table used for
// Java's single draw (StandardRoom.h).
#pragma once

#include <array>

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/StatuesRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {
namespace exit {

class StatuesExitRoom : public StatuesRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit."
		"StatuesExitRoom";

	// See the header's CONSTRUCTOR DEVIATION note.
	StatuesExitRoom();

	// Java: @Override public float[] sizeCatProbs() (:35-38)
	std::array<float, 3> sizeCatProbs() const override;

	// Java: @Override public boolean isExit() (:40-43)
	bool isExit() const override;

	// Java: @Override public void paint(Level level) (:45-93)
	void paint(Level& level) override;

	// Java: @Override public boolean canPlaceCharacter(Point p, Level l)
	// (:95-98)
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
