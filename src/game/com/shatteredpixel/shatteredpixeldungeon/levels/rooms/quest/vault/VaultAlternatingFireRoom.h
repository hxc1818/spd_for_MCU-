// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault.
// VaultAlternatingFireRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   quest/vault/VaultAlternatingFireRoom.java (77 lines)
//
// WHAT THIS IS: an 11x11 vault room with a pedestal at the centre and an
// alternating grid of flame traps. The trap grid is driven by VaultLevel's
// VaultFlameTrap (unported), so the C++ paint keeps the exact loop and
// alternation but omits the trap setup.
//
// UNPORTED: VaultLevel.createEquipment + Level::drop (VaultLevel is a registry
// stub at this commit and Level::drop is itself a loud stub), and
// VaultLevel.VaultFlameTrap.setupTrap (VaultLevel unported).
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

class VaultAlternatingFireRoom : public VaultRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
		"VaultAlternatingFireRoom";

	// Java: @Override public void paint(Level level) (:35-65)
	void paint(Level& level) override;

	// Java: @Override public boolean canPlaceItem(Point p, Level l) (:68-70)
	bool canPlaceItem(const spd::game::com::watabou::utils::Point& p,
	                  Level& l) const override;

	// Java: @Override public boolean canPlaceCharacter(Point p, Level l)
	// (:73-75)
	bool canPlaceCharacter(const spd::game::com::watabou::utils::Point& p,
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
