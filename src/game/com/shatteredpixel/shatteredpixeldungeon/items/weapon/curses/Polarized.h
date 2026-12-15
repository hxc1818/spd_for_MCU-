// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// curses.Polarized (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   curses/Polarized.java (59 lines):
//     * proc() (:38-47): the 1/2 proc roll either multiplies the damage by
//       1.5 (rounded like Java) or zeroes it;
//     * curse() is true (:50-52);
//     * the black glowing tint (:55-57) is the unported sprite layer.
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

class Polarized : public Weapon::Enchantment {
public:
	// Java (:38-47).
	int proc(Weapon& weapon, actors::Char& attacker,
	         actors::Char& defender, int damage) override;

	// Java (:50-52).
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
