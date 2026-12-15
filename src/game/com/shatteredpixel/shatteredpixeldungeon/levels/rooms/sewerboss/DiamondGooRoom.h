// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.sewerboss.DiamondGooRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   sewerboss/DiamondGooRoom.java (73 lines)
//
// WHAT THIS IS: a Goo arena shaped like a diamond of floor inside a square
// wall, with a cross of water in the middle and the Goo boss standing at the
// centre. Each connected door gets a short corridor punched through the wall
// until it reaches the diamond floor.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/sewerboss/GooBossRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace sewerboss {

class DiamondGooRoom : public GooBossRoom {
public:
	DiamondGooRoom() = default;
	~DiamondGooRoom() override = default;

	// Java: public void paint(Level level) (:42-75)
	void paint(Level& level) override;

	// Java: @Override public boolean canPlaceWater(Point p) (:77-80) -- false.
	bool canPlaceWater(
		const spd::game::com::watabou::utils::Point& p) const override;

	// Registry identity.
	const char* javaClassName() const override;
};

}  // namespace sewerboss
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
