// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// enchantments.Blooming (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   enchantments/Blooming.java (117 lines):
//
//   * proc() (:41-89): the level-scaled proc chance
//     (level+1)/(level+3) * procChanceMultiplier, the fractional plant count
//     (1.5 + 0.1*level) * max(1, chance) rounded up/down by one more draw,
//     the grass on the defender's cell first, then a shuffled NEIGHBOURS8
//     walk (the attacker's cell last, only when adjacent) planting until the
//     count runs out;
//   * plantGrass() (:91-105): the EMPTY/EMPTY_DECO/EMBERS/GRASS/
//     FURROWED_GRASS + no-plant gate, HIGH_GRASS while regeneration is on and
//     FURROWED_GRASS otherwise, through Level.set.
//
// NOT PORTED (visual-only, headless):
//   * glowing() (:107-109) -- ItemSprite.Glowing is unported;
//   * GameScene.updateMap(cell) and the LeafParticle burst (:102-103) --
//     no rendering in the headless port (Level.set updates the flags).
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

class Blooming : public Weapon::Enchantment {
public:
	// Java's implicit no-arg constructor (the registry factory needs it).
	Blooming() = default;
	~Blooming() override = default;

	// Java (:41-89).
	int proc(Weapon& weapon, actors::Char& attacker, actors::Char& defender,
	         int damage) override;

	// Java (:46), through the headless generic multiplier.
	float procChanceMultiplier(actors::Char& attacker) override;

	// Java (:91-105). Private in Java; public here because the proc's RNG
	// path is hard to observe otherwise (the WandOfLightning precedent).
	bool plantGrass(int cell);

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
