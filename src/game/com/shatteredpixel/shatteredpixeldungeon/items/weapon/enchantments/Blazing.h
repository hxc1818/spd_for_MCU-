// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// enchantments.Blazing (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   enchantments/Blazing.java (91 lines):
//
//   * proc() (:36-68): the level-scaled proc chance
//     (level+1)/(level+3) * procChanceMultiplier, the Burning reignite at a
//     fixed 8 turns (spending one unit of powerMulti when it had to create the
//     buff), and the leftover direct burn damage
//     round(NormalIntRange(1, 3 + scalingDepth/4) * 0.67f * powerMulti).
//
// NOT PORTED (each documented at its site):
//   * the FlameParticle burst (:66) -- the sprite/particles layer has no port;
//   * glowing() (:70-73) -- ItemSprite.Glowing is unported, so the base
//     Enchantment has no glowing() member at all.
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

class Blazing : public Weapon::Enchantment {
public:
	// Java's implicit no-arg constructor (the registry factory needs it).
	Blazing() = default;
	~Blazing() override = default;

	// Java (:36-68).
	int proc(Weapon& weapon, actors::Char& attacker, actors::Char& defender,
	         int damage) override;

	// Java (:39), through the headless generic multiplier.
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
