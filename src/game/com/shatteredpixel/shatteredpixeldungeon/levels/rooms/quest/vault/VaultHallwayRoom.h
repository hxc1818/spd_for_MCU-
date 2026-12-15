// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault.
// VaultHallwayRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   quest/vault/VaultHallwayRoom.java (171 lines)
//
// WHAT THIS IS: the cross-shaped 21x11 / 11x21 vault hallway. It carves the
// cross, picks one loot spot away from the doors (the centre when both sides
// have doors), places a prize item and one wandering enemy, then draws the
// doorway corridors, including the random side choice for mid-edge doors.
//
// UNPORTED: the enemy spawn needs VaultLevel (createMob tiers, returnMob) and
// the Wave 33A vault mobs. The terrain, loot-spot filtering and every door
// corridor are ported, including the Random.Int(2) side choice.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/VaultLongRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace quest {
namespace vault {

class VaultHallwayRoom : public VaultLongRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
		"VaultHallwayRoom";

	// Java: @Override public void paint(Level level) (:41-169)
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
