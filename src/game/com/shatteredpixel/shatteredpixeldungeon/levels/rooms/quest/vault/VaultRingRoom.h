// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault.VaultRingRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   quest/vault/VaultRingRoom.java (99 lines)
//
// WHAT THIS IS: an 11x11 vault room painted as a wall ring around an open
// ring of floor, with one wandering enemy placed on one of the four inner
// corners. Next to the entrance only the two T1 vault mobs are accepted.
//
// UNPORTED: the enemy block needs VaultLevel (createMob's tier rotation,
// T1Mobs/T2Mobs/T3Mobs, returnMob) plus the Wave 33A vault mobs
// (VaultSkeleton, VaultDM100); neither exists at this commit. The terrain and
// door painting is complete. See the .cpp for the exact omitted lines.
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

class VaultRingRoom : public VaultRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
		"VaultRingRoom";

	// Java: @Override public void paint(Level level) (:39-98)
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
