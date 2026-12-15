// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// enchantments.Eldritch (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   enchantments/Eldritch.java (73 lines):
//
//   * proc() (:41-63): the level-scaled proc chance
//     (level+1)/(level+4) * procChanceMultiplier, then a walk over
//     Actor.chars(): every char that is neither attacker nor defender, is of a
//     different alignment, and can see either of the two cells gets either
//     Vertigo (5 turns, when it is the hero -- applied to the defender) or
//     Terror (powerMulti*5 turns, with `object` set to the attacker's id).
//
// NOT PORTED (each documented at its site):
//   * the Flare effect (:65) -- the effects layer has no port;
//   * glowing() (:67-70) -- ItemSprite.Glowing is unported.
//
// procChanceMultiplier() is overridden with the headless subset of Java's
// generic multiplier; see EnchantmentProc.h.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace weapon {
namespace enchantments {

class Eldritch : public Weapon::Enchantment {
public:
	// Java's implicit no-arg constructor (the registry factory needs it).
	Eldritch() = default;
	~Eldritch() override = default;

	// Java (:41-63).
	int proc(Weapon& weapon, actors::Char& attacker, actors::Char& defender,
	         int damage) override;

	// Java (:44), through the headless generic multiplier.
	float procChanceMultiplier(actors::Char& attacker) override;

	// -fno-rtti seams (see Item.h / Weapon.h).
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

}  // namespace enchantments
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
