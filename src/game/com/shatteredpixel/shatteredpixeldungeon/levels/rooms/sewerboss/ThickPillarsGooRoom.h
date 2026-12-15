// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.sewerboss.
// ThickPillarsGooRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   sewerboss/ThickPillarsGooRoom.java (58 lines)
//
// WHAT THIS IS: a Goo arena filled with water, with four thick wall pillars
// around the centre and a walkable perimeter path connecting the doors. The
// Goo boss stands at the centre.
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

class ThickPillarsGooRoom : public GooBossRoom {
public:
	ThickPillarsGooRoom() = default;
	~ThickPillarsGooRoom() override = default;

	// Java: public void paint(Level level) (:40-65)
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
