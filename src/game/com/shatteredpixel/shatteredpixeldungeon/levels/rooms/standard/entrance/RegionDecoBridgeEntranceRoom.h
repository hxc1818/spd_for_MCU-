// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.
// RegionDecoBridgeEntranceRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/entrance/RegionDecoBridgeEntranceRoom.java
//
// WHAT THIS IS: the region-decorated bridge standard room as a level
// entrance. It raises the minimum size to 8, then picks a random inner cell
// that is outside the bridge space strip and has no REGION_DECO_ALT in its 8
// neighbours, writes ENTRANCE and records a REGULAR_ENTRANCE transition.
// No sizeCatProbs() override exists in Java, so the inherited size table (and
// its single constructor draw) is unchanged.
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
namespace entrance {

class RegionDecoBridgeEntranceRoom : public RegionDecoBridgeRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance."
		"RegionDecoBridgeEntranceRoom";

	// Java: @Override public int minWidth()/minHeight()
	int minWidth() const override;
	int minHeight() const override;

	// Java: @Override public boolean isEntrance() { return true; }
	bool isEntrance() const override;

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
