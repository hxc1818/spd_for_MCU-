// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// curses.Wondrous (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   curses/Wondrous.java (68 lines):
//     * proc() (:43-58): the 1/8 proc roll, then a random valid CursedWand
//       effect aimed from the attacker at the defender, positive-only with
//       WondrousResin's chance;
//     * curse() is true (:61-63);
//     * the black glowing tint (:66-68) is the unported sprite layer.
//
// UNPORTED DEPENDENCIES: neither CursedWand nor WondrousResin has a C++ port,
// so the triggered effect is a loud refusal naming both, and the rainbow
// particle burst is skipped (VFX). The class names are still looked up in the
// registry (spd::findClass) so the refusal distinguishes "not ported" from
// "ported but its effect API is still missing".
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

class Wondrous : public Weapon::Enchantment {
public:
	// Java (:43-58).
	int proc(Weapon& weapon, actors::Char& attacker,
	         actors::Char& defender, int damage) override;

	// Java (:61-63).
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
