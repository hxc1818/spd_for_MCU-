// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// enchantments.Projecting (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   enchantments/Projecting.java (47 lines):
//
//   * proc() (:33-37): a no-op that returns the damage unchanged -- the
//     enchantment's whole effect is the reach increase read by
//     Weapon.reachFactor() and MissileWeapon.throwPos().
//
// NOT PORTED: glowing() (:39-43) -- ItemSprite.Glowing is unported.
//
// REACH: Weapon::reachFactor() is already ported and keys the bonus on
// hasEnchant(Projecting) + Enchantment.genericProcChanceMultiplier(). The
// latter is a loud stub in Weapon.cpp (RingOfArcana, Berserk, RunicBlade,
// Smite, ElementalStrike, Talent), so the +round(multiplier) term cannot be
// exercised until those are ported; this class supplies the enchantment the
// predicate matches.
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

class Projecting : public Weapon::Enchantment {
public:
	// Java's implicit no-arg constructor (the registry factory needs it).
	Projecting() = default;
	~Projecting() override = default;

	// Java (:33-37).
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
