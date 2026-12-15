// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// enchantments.Lucky (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   enchantments/Lucky.java (91 lines):
//
//   * proc() (:37-60): the level-scaled proc chance
//     (level+4)/(level+40) * procChanceMultiplier, then the LuckProc ring
//     level -10 + round(5*powerMulti) (default -5: 80% common, 20% uncommon);
//     a failed roll detaches a LuckProc from the same defender, so a later
//     failure overrides an earlier success in multi-hit attacks;
//   * LuckProc (:80-90): the one-shot buff; act() detaches and returns true,
//     genLoot() detaches and rolls a consumable drop.
//
// LOUD STUBS (RingOfWealth is not ported):
//   * Lucky::genLoot() (:63-66) and LuckProc::genLoot() (:87-90) refuse,
//     naming RingOfWealth.genConsumableDrop;
//   * showFlare(Visual) (:68-70) is not declared at all: Visual and the flare
//     are visual-only and have no port.
//
// procChanceMultiplier() is overridden with the headless subset of Java's
// generic multiplier; see EnchantmentProc.h.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace weapon {
namespace enchantments {

class Lucky : public Weapon::Enchantment {
public:
	// Java's implicit no-arg constructor (the registry factory needs it).
	Lucky() = default;
	~Lucky() override = default;

	// Java (:37-60).
	int proc(Weapon& weapon, actors::Char& attacker, actors::Char& defender,
	         int damage) override;

	// Java (:42), through the headless generic multiplier.
	float procChanceMultiplier(actors::Char& attacker) override;

	// Java (:63-66). LOUD STUB -- RingOfWealth is unported.
	static spd::Ref<Item> genLoot();

	// Java (:80-90): public static class LuckProc extends Buff.
	class LuckProc;

	// -fno-rtti seams (see Item.h / Weapon.h).
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

// Out of line after Lucky's closing brace (the C++ nested-class rule).
class Lucky::LuckProc : public actors::buffs::Buff {
public:
	LuckProc() = default;
	~LuckProc() override = default;

	// Java: private int ringLevel = -5; (:82). Private in Java; public here as
	// the test seam (the WandOfLightning "protected for tests" precedent),
	// since the field has no other observable surface.
	int32_t ringLevel = -5;

	// Java (:85-88): detach + true.
	bool act() override;

	// Java (:90): detach, then roll the consumable drop. LOUD STUB.
	spd::Ref<Item> genLoot();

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
