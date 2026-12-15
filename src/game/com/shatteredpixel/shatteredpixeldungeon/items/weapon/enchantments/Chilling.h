// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// enchantments.Chilling (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   enchantments/Chilling.java (71 lines):
//
//   * proc() (:37-58): the level-scaled proc chance
//     (level+1)/(level+4) * procChanceMultiplier, then 3*powerMulti turns of
//     Chill -- capped at 6*powerMulti minus the Chill already on the target --
//     applied through Buff.affect(Char, Class, float).
//
// NOT PORTED (each documented at its site):
//   * the Splash.at(...) spray (:57) -- the sprite/effects layer has no port;
//   * glowing() (:60-64) -- ItemSprite.Glowing is unported.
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

class Chilling : public Weapon::Enchantment {
public:
	// Java's implicit no-arg constructor (the registry factory needs it).
	Chilling() = default;
	~Chilling() override = default;

	// Java (:37-58).
	int proc(Weapon& weapon, actors::Char& attacker, actors::Char& defender,
	         int damage) override;

	// Java (:40), through the headless generic multiplier.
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
