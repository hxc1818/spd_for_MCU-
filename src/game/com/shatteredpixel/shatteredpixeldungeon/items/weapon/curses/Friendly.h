// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// curses.Friendly (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   curses/Friendly.java (79 lines):
//     * proc() (:45-65): a hit against a char the attacker is already charmed
//       by deals no damage; then the 1/10 proc roll charms the attacker for 10
//       turns and the defender for 5, each pointing at the other, with the
//       defender's charm ignoring its next hit;
//     * curse() is true (:68-70);
//     * the black glowing tint (:73-75) is the unported sprite layer.
//
// UNPORTED DEPENDENCIES (each skipped at its Java line):
//   * attacker.sprite.centerEmitter().start(Speck.HEART, ...) on both sides
//     -- sprite and particle layers.
//
// Charm is reached through dotted class names and Buff::affect<Charm>, so the
// never-invoked kLinkCharm thunk below keeps Charm.cpp.obj (and its
// SPD_REGISTER_CLASS initializer) in a static-archive link.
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

class Friendly : public Weapon::Enchantment {
public:
	// Java (:45-65).
	int proc(Weapon& weapon, actors::Char& attacker,
	         actors::Char& defender, int damage) override;

	// Java (:68-70).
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
