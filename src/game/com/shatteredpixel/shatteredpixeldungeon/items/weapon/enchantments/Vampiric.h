// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// enchantments.Vampiric (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   enchantments/Vampiric.java (70 lines):
//
//   * proc() (:39-64): the missing-HP heal chance
//     (0.05 + 0.25*missingPercent) * procChanceMultiplier, gated on opposite
//     alignment and on the defender not being NEUTRAL (a Mimic is exempt),
//     then a heal of round(damage*0.5f*powerMulti) capped at the missing HP.
//
// NOT PORTED (each documented at its site):
//   * the floating "+N" healing status (:58-59) -- CharSprite/FloatingText
//     have no port;
//   * glowing() (:66-69) -- ItemSprite.Glowing is unported.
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

class Vampiric : public Weapon::Enchantment {
public:
	// Java's implicit no-arg constructor (the registry factory needs it).
	Vampiric() = default;
	~Vampiric() override = default;

	// Java (:39-64).
	int proc(Weapon& weapon, actors::Char& attacker, actors::Char& defender,
	         int damage) override;

	// Java (:46), through the headless generic multiplier.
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
