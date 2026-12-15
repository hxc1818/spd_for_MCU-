// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault.VaultRingsRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   quest/vault/VaultRingsRoom.java (105 lines)
//
// WHAT THIS IS: an 11x11 vault room with an open floor ring and four 3x3 wall
// blocks in the corners, plus one wandering enemy (no LARGE mobs, T1 only next
// to the entrance) that patrols the nine ring cells.
//
// UNPORTED: the enemy block needs VaultLevel (createMob tiers, returnMob), the
// Wave 33A vault mobs (VaultSkeleton, VaultDM100) and Char.hasProp at runtime
// (the seam exists, but no LARGE vault mob is ported). The terrain and door
// painting is complete.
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

class VaultRingsRoom : public VaultRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
		"VaultRingsRoom";

	// Java: @Override public void paint(Level level) (:41-103)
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
