// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.
// RegionDecoPatchEntranceRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/entrance/RegionDecoPatchEntranceRoom.java
//
// WHAT THIS IS: the region-decorated patch standard room as a level entrance.
// It raises the minimum size to 7, refuses merging on floors 1-2 and traps on
// floor 1, then picks a random inner cell that is not REGION_DECO (retrying 30
// times before relaxing to "has a non-deco 4-neighbour") and has no mob,
// clears its 8 neighbours to EMPTY, writes ENTRANCE, records SURFACE on floor
// 1 / REGULAR_ENTRANCE otherwise, and places the early guide pages.
// No sizeCatProbs() override exists in Java, so the inherited size table (and
// its single constructor draw) is unchanged.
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
namespace entrance {

class RegionDecoPatchEntranceRoom : public RegionDecoPatchRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance."
		"RegionDecoPatchEntranceRoom";

	// Java: @Override public int minHeight()/minWidth()
	int minHeight() const override;
	int minWidth() const override;

	// Java: @Override public boolean isEntrance() { return true; }
	bool isEntrance() const override;

	// Java: @Override public boolean canMerge(Level l, Room other, Point p,
	//                                          int mergeTerrain)
	bool canMerge(Level& l, Room& other,
	              const spd::game::com::watabou::utils::Point& p,
	              int mergeTerrain) override;

	// Java: @Override public boolean canPlaceTrap(Point p)
	bool canPlaceTrap(const spd::game::com::watabou::utils::Point& p) const override;

	// Java: @Override public void paint(Level level)
	void paint(Level& level) override;

	// Registry identity.
	const char* javaClassName() const override;
};

}  // namespace entrance
}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
