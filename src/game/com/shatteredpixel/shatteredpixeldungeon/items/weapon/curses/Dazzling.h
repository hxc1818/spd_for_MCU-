// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// curses.Dazzling (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   curses/Dazzling.java (76 lines):
//     * proc() (:47-66): the 1/10 proc roll, then for every Char whose field
//       of view covers the defender: Blindness for 10 turns on the attacker,
//       5 turns on everyone else, and the white screen flash when that char is
//       the hero. The blast sound only plays when the attacker or defender is
//       in the hero's FOV (:62-64);
//     * curse() is true (:69-71);
//     * the black glowing tint (:74-76) is the unported sprite layer.
//
// UNPORTED DEPENDENCIES (each skipped at its Java line):
//   * Sample.INSTANCE.play(Assets.Sounds.BLAST) -- audio only.
//
// Blindness is reached through Buff::prolong<Blindness> and its dotted class
// name, so the never-invoked kLinkBlindness thunk below keeps Blindness.cpp.obj
// (and its SPD_REGISTER_CLASS initializer) in a static-archive link.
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

class Dazzling : public Weapon::Enchantment {
public:
	// Java (:47-66).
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
