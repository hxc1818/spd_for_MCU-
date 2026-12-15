// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.sewerboss.
// ThinPillarsGooRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   sewerboss/ThinPillarsGooRoom.java (71 lines)
//
// WHAT THIS IS: a Goo arena filled with water, with thin wall crossbars near
// the four sides and a walkable perimeter path connecting the doors. The Goo
// boss stands at the centre. The bar lengths grow with the room's size.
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

class ThinPillarsGooRoom : public GooBossRoom {
public:
	ThinPillarsGooRoom() = default;
	~ThinPillarsGooRoom() override = default;

	// Java: public void paint(Level level) (:40-68)
	void paint(Level& level) override;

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
