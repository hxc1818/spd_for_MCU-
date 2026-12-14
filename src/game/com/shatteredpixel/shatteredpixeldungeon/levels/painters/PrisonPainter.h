// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.painters.PrisonPainter
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/painters/
//   PrisonPainter.java (110 lines)
//
// WHAT THIS IS: the Prison decoration pass -- wall/empty deco from neighbour
// counts, chasm deco inside non-special rooms, and the wall-top decoration
// loops. Pure map painting plus Random draws.
//
// `r instanceof FissureRoom` / `ChasmBridgeRoom` (:71-75) are concrete room
// classes that are not ported; the -fno-rtti isInstanceOf() chain (Room.h)
// answers false for them, exactly as no such object can exist in this build.
// `r instanceof SpecialRoom` skips special rooms; none is ported either.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/RegularPainter.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace painters {

class PrisonPainter : public RegularPainter {
public:
	PrisonPainter() = default;
	~PrisonPainter() override = default;

protected:
	// Java: @Override protected void decorate(Level level,
	//                                          ArrayList<Room> rooms)
	// (:36-109)
	void decorate(Level& level, spd::ArrayList<Room*>& rooms) override;
};

}  // namespace painters
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
