// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault.
// VaultQuadrantsRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   quest/vault/VaultQuadrantsRoom.java (149 lines)
//
// WHAT THIS IS: an 11x11 vault room split into four quadrants by wall arms
// from the four edges, with a statue at the centre. A wandering enemy (and its
// chest treasure) is placed in a corner away from the doors.
//
// UNPORTED: the enemy/treasure block needs VaultLevel (createMob tiers,
// createEquipment, returnMob), Elemental and the Wave 33A vault mobs, and
// Level::drop is itself a loud stub. The quadrant geometry, the statue and the
// spawn-corner filtering are ported. Java's canConnect(Point) override cannot
// be represented because Room::canConnect is non-virtual in the C++ base.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/VaultRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace quest {
namespace vault {

class VaultQuadrantsRoom : public VaultRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
		"VaultQuadrantsRoom";

	// Java: @Override public void paint(Level level) (:43-141)
	void paint(Level& level) override;

	// Registry identity.
	const char* javaClassName() const override;
};

}  // namespace vault
}  // namespace quest
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
