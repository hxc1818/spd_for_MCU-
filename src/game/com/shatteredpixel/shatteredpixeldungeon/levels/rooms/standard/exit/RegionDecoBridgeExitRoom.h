// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.
// RegionDecoBridgeExitRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/exit/RegionDecoBridgeExitRoom.java (80 lines) on
//   RegionDecoBridgeRoom.
//
// WHAT THIS IS: the exit flavour of the region-decoration bridge room. It
// keeps drawing a random inner cell until it is outside the bridge's open
// space and has no REGION_DECO_ALT in its 8 neighbours, then drops the EXIT
// and records the REGULAR_EXIT transition. canPlaceCharacter() also excludes
// the exit cell.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/RegionDecoBridgeRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {
namespace exit {

class RegionDecoBridgeExitRoom : public RegionDecoBridgeRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit."
		"RegionDecoBridgeExitRoom";

	// Java: @Override public int minWidth()/minHeight() (:34-42)
	int minWidth() const override;
	int minHeight() const override;

	// Java: @Override public boolean isExit() (:44-47)
	bool isExit() const override;

	// Java: @Override public void paint(Level level) (:49-73)
	void paint(Level& level) override;

	// Java: @Override public boolean canPlaceCharacter(Point p, Level l)
	// (:75-78)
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
