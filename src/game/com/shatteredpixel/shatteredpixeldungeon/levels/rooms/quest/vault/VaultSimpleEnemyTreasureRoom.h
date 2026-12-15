// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault.
// VaultSimpleEnemyTreasureRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   quest/vault/VaultSimpleEnemyTreasureRoom.java (137 lines)
//
// WHAT THIS IS: an 11x11 vault room whose paint rolls one of four sealed
// 6x6 treasure alcoves (with a 4x4 EMPTY_SP interior), spawns one T2+ enemy
// and drops a chest of tiered equipment next to it.
//
// UNPORTED: the enemy/treasure block needs VaultLevel (createMob tiers,
// T1Mobs/T2Mobs/T3Mobs, createEquipment, returnMob), Elemental, the Wave 33A
// vault mobs, and Level::drop (a loud stub). The four alcove layouts and
// canPlaceItem() are ported.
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

class VaultSimpleEnemyTreasureRoom : public VaultRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
		"VaultSimpleEnemyTreasureRoom";

	// Java: @Override public void paint(Level level) (:39-126)
	void paint(Level& level) override;

	// Java: @Override public boolean canPlaceItem(Point p, Level l)
	// (:128-135): no random items in the centre.
	bool canPlaceItem(const spd::game::com::watabou::utils::Point& p,
	                  Level& l) const override;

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
