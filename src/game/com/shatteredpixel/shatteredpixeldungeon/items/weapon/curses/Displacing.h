// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// curses.Displacing (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   curses/Displacing.java (77 lines):
//     * proc() (:48-68): the 1/12 proc roll, then (for a non-IMMOVABLE
//       defender) ScrollOfTeleportation.teleportChar(defender), the light
//       particle at the old cell when it was visible, and the HUNTING ->
//       WANDERING reset for a teleported Mob;
//     * curse() is true (:71-73);
//     * the black glowing tint (:76-77) is the unported sprite layer.
//
// UNPORTED DEPENDENCIES (each skipped at its Java line):
//   * CellEmitter.get(oldpos).start(Speck...) -- particle VFX only.
//
// `defender instanceof Mob` uses the port's hierarchy seam: Hero and Mob are
// the only direct Char subclasses in the Java tree (Char::asHero() is null for
// a Mob), the same reading FlashingTrap and GeyserTrap document.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace weapon {
namespace curses {

class Displacing : public Weapon::Enchantment {
public:
	// Java (:48-68).
	int proc(Weapon& weapon, actors::Char& attacker,
	         actors::Char& defender, int damage) override;

	// Java (:71-73).
	bool curse() override;

	const char* javaClassName() const override;
	const messages::MessageClass* messageClass() const override;
};

}  // namespace curses
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
