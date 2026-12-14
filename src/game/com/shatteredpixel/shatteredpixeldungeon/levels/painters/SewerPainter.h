// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.painters.SewerPainter
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/painters/
//   SewerPainter.java (74 lines)
//
// WHAT THIS IS: the Sewers decoration pass. Pure map painting over
// Level/ Terrain with Random draws -- no rooms, no items, no mobs. Fully ported.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/RegularPainter.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace painters {

class SewerPainter : public RegularPainter {
public:
	SewerPainter() = default;
	~SewerPainter() override = default;

protected:
	// Java: @Override protected void decorate(Level level,
	//                                          ArrayList<Room> rooms)
	// (:33-73)
	void decorate(Level& level, spd::ArrayList<Room*>& rooms) override;
};

}  // namespace painters
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
