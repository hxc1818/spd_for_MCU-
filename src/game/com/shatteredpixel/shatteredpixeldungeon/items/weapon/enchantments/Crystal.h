// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// enchantments.Crystal (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   enchantments/Crystal.java (241 lines):
//
//   * the durability state (`durability`, the lagging `visualDurability`,
//     `thrownWeapon`) and its save keys (:47-53, :197-213);
//   * proc() (:55-113): the hero-only wear path (50 average uses at +0 down
//     to 30 at +6, halved average uses only for melee weapons, scaled by
//     delayFactor), the visual-durability gate and its flawed/cracked/
//     shattered thresholds, the CrystalRepair refresh, and the 33% magic
//     damage every proc deals;
//   * setThrownWep()/setDurability()/repair() (:115-171), including the
//     nullptr overload that stands in for Java's `repair(null, ...)`;
//   * desc() (:183-195) with the perfect/fine/flawed/cracked/thrown suffix;
//   * CrystalRepair (:215-240): the revive-persisting buff that repairs every
//     Crystal-enchanted weapon in a hero's belongings while regeneration is
//     on.
//
// UNPORTED DETAILS (each documented at its site):
//   * glowing() (:173-181) -- ItemSprite.Glowing is unported;
//   * GLog/Sample/Splash alert lines -- the visual and log layers are
//     unported; the durability arithmetic is real;
//   * DriedRose.GhostHero and DriedRose's ghost weapon -- the class is not
//     ported; a char claiming that class refuses loudly, and the rose item
//     simply cannot exist;
//   * the 33% magic-damage multiplier uses EnchantmentProc's headless
//     genericProcChanceMultiplier subset, because Weapon's own static is a
//     loud stub (no multiplier source is ported);
//   * the hero wear path calls Weapon::delayFactor(hero), whose baseDelay
//     hero branch is still a loud stub (Hero::STR); the arithmetic around it
//     is Java's.
#pragma once

#include <cstddef>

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

class Crystal : public Weapon::Enchantment {
public:
	// Java's implicit no-arg constructor (the registry factory needs it).
	Crystal() = default;
	~Crystal() override = default;

	// Java (:55-113).
	int proc(Weapon& weapon, actors::Char& attacker, actors::Char& defender,
	         int damage) override;

	// Java (:115-117).
	void setThrownWep();

	// Java (:119-121).
	void setDurability(float amount);

	// Java (:123-171). `inRose` is the DriedRose.GhostHero path.
	void repair(Weapon& w, bool inRose, float amount);

	// Java's null argument (ElementalStrike calls repair(null, false, ...)):
	// `null instanceof MissileWeapon` is false, so only the durability branch
	// runs.
	void repair(std::nullptr_t w, bool inRose, float amount);

	// Java (:183-195).
	spd::String desc() override;

	// Java (:197-213).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java (:215-240): public static class CrystalRepair extends Buff.
	class CrystalRepair;

	// -fno-rtti seams (see Item.h / Weapon.h).
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;

	// Java-private fields exposed as the test seam (the Lucky::LuckProc
	// ringLevel precedent): the durability heuristics have no other
	// observable surface in the headless port.
	float durability = 100.0f;
	float visualDurability = 100.0f;
	bool thrownWeapon = false;

private:
	// The shared else branch of repair() (:136-165): Java's durability
	// heuristic. Called by both repair() overloads when the weapon is not a
	// MissileWeapon (including null).
	void repairDurability(bool inRose, float amount);
};

// Out of line after Crystal's closing brace (the C++ nested-class rule).
class Crystal::CrystalRepair : public actors::buffs::Buff {
public:
	// Java's instance initializer (:217-220): revivePersists = true.
	CrystalRepair();
	~CrystalRepair() override = default;

	// Java (:222-238).
	bool act() override;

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
