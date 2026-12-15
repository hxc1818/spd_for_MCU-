// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.sewerboss.
// SewerBossEntranceRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   sewerboss/SewerBossEntranceRoom.java (68 lines)
//
// WHAT THIS IS: the Goo boss floor's entrance room. It is a regular
// EntranceRoom with a 7x7 minimum, decorated with a WALL_DECO row and a WATER
// row along the top, placing the ENTRANCE cell at a random inner point (like
// EntranceRoom, retrying while a mob stands there) and recording the
// REGULAR_ENTRANCE transition. Doors on the top edge draw water inward.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/entrance/EntranceRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace sewerboss {

class SewerBossEntranceRoom : public standard::entrance::EntranceRoom {
public:
	SewerBossEntranceRoom() = default;
	~SewerBossEntranceRoom() override = default;

	// Java: @Override public int minWidth() (:35-38) / minHeight() (:39-42)
	int minWidth() const override;
	int minHeight() const override;

	// Java: public void paint(Level level) (:44-66)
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
