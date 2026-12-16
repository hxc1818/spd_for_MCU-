// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.
// RegionDecoPatchExitRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/exit/RegionDecoPatchExitRoom.java (86 lines) on
//   RegionDecoPatchRoom.
//
// WHAT THIS IS: the exit flavour of the region-decoration patch room. It picks
// a random inner cell that is not REGION_DECO and holds no mob -- after 30
// failed tries it settles for any cell with a non-REGION_DECO orthogonal
// neighbour -- then drops the EXIT, clears its 8 neighbours to EMPTY and
// records the REGULAR_EXIT transition. canPlaceCharacter() also excludes the
// exit cell.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/RegionDecoPatchRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {
namespace exit {

class RegionDecoPatchExitRoom : public RegionDecoPatchRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit."
		"RegionDecoPatchExitRoom";

	// Java: @Override public int minHeight()/minWidth() (:34-42)
	int minHeight() const override;
	int minWidth() const override;

	// Java: @Override public boolean isExit() (:44-47)
	bool isExit() const override;

	// Java: @Override public void paint(Level level) (:49-79)
	void paint(Level& level) override;

	// Java: @Override public boolean canPlaceCharacter(Point p, Level l)
	// (:81-84)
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
