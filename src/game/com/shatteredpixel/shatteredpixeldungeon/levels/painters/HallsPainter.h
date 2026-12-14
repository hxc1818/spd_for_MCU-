// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.painters.HallsPainter
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/painters/
//   HallsPainter.java (76 lines)
//
// WHAT THIS IS: the Demon Halls decoration pass -- EMPTY_DECO weighted by the
// number of passable neighbours, WALL_DECO on plain walls, REGION_DECO_ALT
// variants, and the same unconnected-neighbour room merge as CavesPainter.
// Pure map painting plus Random draws; fully ported.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/RegularPainter.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace painters {

class HallsPainter : public RegularPainter {
public:
	HallsPainter() = default;
	~HallsPainter() override = default;

protected:
	// Java: @Override protected void decorate(Level level,
	//                                          ArrayList<Room> rooms)
	// (:34-75)
	void decorate(Level& level, spd::ArrayList<Room*>& rooms) override;
};

}  // namespace painters
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
