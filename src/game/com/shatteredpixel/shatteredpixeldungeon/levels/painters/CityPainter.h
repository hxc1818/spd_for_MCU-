// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.painters.CityPainter
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/painters/
//   CityPainter.java (55 lines)
//
// WHAT THIS IS: the City decoration pass -- EMPTY_DECO on empty tiles and
// WALL_DECO on wall tiles whose tile below is not wall-stitcheable, at a depth-
// dependent rate (Random.Int(21 - Dungeon.depth), so a negative bound makes
// every wall deco). Pure map painting plus Random draws; fully ported.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/RegularPainter.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace painters {

class CityPainter : public RegularPainter {
public:
	CityPainter() = default;
	~CityPainter() override = default;

protected:
	// Java: @Override protected void decorate(Level level,
	//                                          ArrayList<Room> rooms)
	// (:36-52)
	void decorate(Level& level, spd::ArrayList<Room*>& rooms) override;
};

}  // namespace painters
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
