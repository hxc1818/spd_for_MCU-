// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// enchantments.Corrupting (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   enchantments/Corrupting.java (108 lines):
//
//   * proc() (:42-62): the level-scaled proc chance
//     (level+5)/(level+20) * procChanceMultiplier gated by an ALLY attacker,
//     a Corruption-immune or already-corrupted defender, `defender instanceof
//     Mob` and a live defender; then the CorruptingTracker on the defender
//     carries max(1, chance);
//   * CorruptingTracker (:64-106): a VFX-priority one-shot buff whose
//     detach() converts a defender that died during the attack through
//     Multiplicity.duplicate, then heals and corrupts the copy, with one
//     Adrenaline turn per 20% proc chance above 100%.
//
// UNPORTED DETAILS (each documented at its site):
//   * glowing() (:108-110) -- ItemSprite.Glowing is unported;
//   * target.sprite.killAndErase() -- CharSprite is unported; skipped with
//     the headless null sprite and refused loudly if one ever exists;
//   * GameScene.add(m) is ported as its real half, Actor.add(m).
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

class Corrupting : public Weapon::Enchantment {
public:
	// Java's implicit no-arg constructor (the registry factory needs it).
	Corrupting() = default;
	~Corrupting() override = default;

	// Java (:42-62).
	int proc(Weapon& weapon, actors::Char& attacker, actors::Char& defender,
	         int damage) override;

	// Java (:46), through the headless generic multiplier.
	float procChanceMultiplier(actors::Char& attacker) override;

	// Java (:64-106): public static class CorruptingTracker extends Buff.
	class CorruptingTracker;

	// -fno-rtti seams (see Item.h / Weapon.h).
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

// Out of line after Corrupting's closing brace (the C++ nested-class rule).
class Corrupting::CorruptingTracker : public actors::buffs::Buff {
public:
	CorruptingTracker();
	~CorruptingTracker() override = default;

	// Java: float powerMulti = 1f; (:71). Package-private in Java; public here
	// as the test seam.
	float powerMulti = 1.0f;

	// Java (:73-77).
	bool act() override;

	// Java (:79-104).
	void detach() override;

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
