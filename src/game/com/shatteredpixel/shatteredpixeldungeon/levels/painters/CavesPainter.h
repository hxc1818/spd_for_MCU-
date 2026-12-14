// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.painters.CavesPainter
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/painters/
//   CavesPainter.java (148 lines)
//
// WHAT THIS IS: the Caves decoration pass. It merges unconnected neighbouring
// rooms (filling the merge seam with REGION_DECO or CHASM), erodes the four
// inner corners of standard rooms, scatters EMPTY_DECO, and finally sprinkles
// WALL_DECO "gold" on wall tiles above floor.
//
// `room instanceof StandardRoom` uses the -fno-rtti isInstanceOf() chain
// (Room.h). `room instanceof BlacksmithRoom` is a concrete, unported standard
// room; no such object can exist in this build, so the check is false, exactly
// as the Java check is for every room that can be constructed here.
//
// generateGold() is virtual because MiningLevelPainter overrides it
// (MiningLevelPainter.java:53-118).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/RegularPainter.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace painters {

class CavesPainter : public RegularPainter {
public:
	CavesPainter() = default;
	~CavesPainter() override = default;

protected:
	// Java: @Override protected void decorate(Level level,
	//                                          ArrayList<Room> rooms)
	// (:36-133)
	void decorate(Level& level, spd::ArrayList<Room*>& rooms) override;

	// Java: protected void generateGold(Level level,
	//                                   ArrayList<Room> rooms) (:135-147)
	virtual void generateGold(Level& level, spd::ArrayList<Room*>& rooms);
};

}  // namespace painters
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
