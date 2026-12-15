// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.sewerboss.WalledGooRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   sewerboss/WalledGooRoom.java (71 lines)
//
// WHAT THIS IS: a Goo arena with concentric wall / spiky floor / plain floor
// layers, four L-shaped wall pillars in the corners, a cross of water and the
// Goo boss at the centre.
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

class WalledGooRoom : public GooBossRoom {
public:
	WalledGooRoom() = default;
	~WalledGooRoom() override = default;

	// Java: public void paint(Level level) (:40-73)
	void paint(Level& level) override;

	// Java: @Override public boolean canPlaceWater(Point p) (:75-78) -- false.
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
