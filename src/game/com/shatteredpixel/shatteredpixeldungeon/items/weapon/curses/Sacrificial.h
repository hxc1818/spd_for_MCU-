// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// curses.Sacrificial (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   curses/Sacrificial.java (74 lines):
//     * proc() (:47-59): the 1/10 proc roll; the attacker's current HP
//       fraction is squared and scaled by its max HP, and a further random
//       roll below HP^2/1000 bleeds the attacker for max(1, that amount),
//       with the curse itself as the bleeding source;
//     * curse() is true (:62-64);
//     * the black glowing tint (:67-69) is the unported sprite layer.
//
// The `getClass()` source of Bleeding.set is the registry entry for this
// class's dotted name (spd::findClass); Bleeding.cpp is anchored by the direct
// set() call.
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

class Sacrificial : public Weapon::Enchantment {
public:
	// Java (:47-59).
	int proc(Weapon& weapon, actors::Char& attacker,
	         actors::Char& defender, int damage) override;

	// Java (:62-64).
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
