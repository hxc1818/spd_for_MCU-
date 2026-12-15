// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// enchantments.Venomous (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   enchantments/Venomous.java (67 lines):
//
//   * proc() (:37-61): the flat 25% proc chance times procChanceMultiplier,
//     then Poison -- created and delayed 3 turns when the defender had none --
//     extended by powerMulti * (level/2f + 3).
//
// NOT PORTED (each documented at its site):
//   * the PoisonParticle splash (:60) -- the particles layer has no port;
//   * glowing() (:63-66) -- ItemSprite.Glowing is unported.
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

class Venomous : public Weapon::Enchantment {
public:
	// Java's implicit no-arg constructor (the registry factory needs it).
	Venomous() = default;
	~Venomous() override = default;

	// Java (:37-61).
	int proc(Weapon& weapon, actors::Char& attacker, actors::Char& defender,
	         int damage) override;

	// Java (:42), through the headless generic multiplier.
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
