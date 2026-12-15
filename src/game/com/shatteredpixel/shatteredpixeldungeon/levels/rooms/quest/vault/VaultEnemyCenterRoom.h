// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault.
// VaultEnemyCenterRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   quest/vault/VaultEnemyCenterRoom.java (141 lines)
//
// WHAT THIS IS: an 11x11 vault room with a walled inner ring opened by four
// line corridors, a wandering enemy in the middle and a chest of equipment on
// the centre pedestal. Random items are forbidden within two cells of the
// centre.
//
// UNPORTED: the enemy/treasure block needs VaultLevel (createMob tiers,
// createEquipment, returnMob), Elemental and the Wave 33A vault mobs, and
// Level::drop is a loud stub. The geometry and canPlaceItem() are ported.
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

class VaultEnemyCenterRoom : public VaultRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
		"VaultEnemyCenterRoom";

	// Java: @Override public void paint(Level level) (:43-131)
	void paint(Level& level) override;

	// Java: @Override public boolean canPlaceItem(Point p, Level l)
	// (:133-140): no random items in the centre.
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
