// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// curses.Pressurized (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   curses/Pressurized.java (73 lines):
//     * proc() (:46-66): the 1/8 proc roll erupts a GeyserTrap on the
//       defender's cell. A melee weapon also aims the centre knock-back at the
//       cell just past the defender along the attacker->defender line when the
//       Ballistica has one. The trap's `source` is this enchantment;
//     * curse() is true (:69-71);
//     * the black glowing tint (:74-76) is the unported sprite layer.
//
// GeyserTrap is fully ported, so activate() is the real trap body (its own
// header documents the ported water/fire/knock-back work). The trap is a plain
// Bundlable with no shared ownership, so a stack instance is Java's `new`.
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

class Pressurized : public Weapon::Enchantment {
public:
	// Java (:46-66).
	int proc(Weapon& weapon, actors::Char& attacker,
	         actors::Char& defender, int damage) override;

	// Java (:69-71).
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
