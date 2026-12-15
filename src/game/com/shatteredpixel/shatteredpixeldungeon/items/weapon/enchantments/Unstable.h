// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// enchantments.Unstable (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   enchantments/Unstable.java (72 lines):
//
//   * proc() (:53-64): consume the attacker's Kinetic.ConservedDamage bonus
//     (read, then detach), dispatch one random on-hit enchantment from the
//     exact Java table order and add the conserved damage back.
//
// The Java `Class<? extends Weapon.Enchantment>[] randomEnchants` array is a
// table of factory functions here: -fno-rtti has no Class objects, and the
// factories are what Reflection.newInstance would call. The table order is
// Java's declaration order because Random.oneOf() draws one index into it.
//
// NOT PORTED: glowing() (:66-68) -- ItemSprite.Glowing is unported.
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

class Unstable : public Weapon::Enchantment {
public:
	// Java's implicit no-arg constructor (the registry factory needs it).
	Unstable() = default;
	~Unstable() override = default;

	// Java (:53-64).
	int proc(Weapon& weapon, actors::Char& attacker, actors::Char& defender,
	         int damage) override;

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
