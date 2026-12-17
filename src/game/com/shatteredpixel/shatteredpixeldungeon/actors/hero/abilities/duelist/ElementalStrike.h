// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// abilities.duelist.ElementalStrike (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/hero/
//   abilities/duelist/ElementalStrike.java (681 lines).
//
// WHAT THIS IS: the Duelist armor ability that performs a guaranteed-hit
// attack and spreads a cone effect matching the enchantment of her weapon.
//
// STRUCTURE: the Java nested helpers $DirectedPowerTracker,
// $ElementalStrikeFurrowCounter and $ElementalStrikeLuckyTracker are
// TOP-LEVEL C++ classes in this namespace named by their Java simple names
// (the Talent.h precedent for Java Outer$Inner). Every javaClassName()/
// messageClass() string keeps the exact '$' JVM binary name.
//
// PORTED IN FULL:
//   * baseChargeUse 25, targetingPrompt(), targetedPos(), desc(), talents()
//     and messageClass();
//   * activate() (:165-243): the armor charge, the Ballistica aim, the
//     ConeAOE, the equipped MeleeWeapon enchantment lookup, and the attack
//     callback body run INLINE (the MagicMissile reset loop, the sprite
//     attack animation and the Sample audio are visual-only): the enemy
//     re-checks, preAttackEffect, perCellEffect, perCharEffect,
//     Invisibility.dispel() and hero.spendAndNext(hero.attackDelay());
//   * preAttackEffect (:246-292), perCellEffect (:305-380) and
//     perCharEffect (:385-652) for every enchantment/curse branch whose
//     dependencies are ported (see the .cpp for the per-branch notes);
//   * DirectedPowerTracker (enchBoost field), ElementalStrikeLuckyTracker
//     (empty Buff) and ElementalStrikeFurrowCounter (revivePersists = true).
//
// SEAMS (documented at the call site in the .cpp, never silently dropped):
//   * hero.attack(enemy, 1, 0, INFINITE_ACCURACY) -- Char::attack is not
//     declared in the port; the branch refuses loudly.
//   * the static effectTypes map (:117-149) maps enchantment classes to
//     MagicMissile constants; MagicMissile is unported and the map is only
//     read by the visual reset loop, so it is not represented.
//   * Crystal's repair(null, ...) call: the ported Crystal::repair takes a
//     Weapon reference and Java passes null there.
//   * icon() is NOT declared: Java returns the unported
//     HeroIcon.ELEMENTAL_STRIKE, so the inherited ArmorAbility::icon() loud
//     stub is the port's answer (ArmorAbility.h's own policy).
//
// TESTABILITY: preAttackEffect/perCellEffect/perCharEffect are private in
// Java and public here so the headless test can pin each enchantment branch
// (the port's documented testability convention, GameScene's test accessors
// being the precedent).
#pragma once

#include <cstdint>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/CounterBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/ArmorAbility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace mechanics {
class ConeAOE;
}  // namespace mechanics

namespace actors {
namespace hero {
namespace abilities {
namespace duelist {

// Java: public class ElementalStrike extends ArmorAbility
// (ElementalStrike.java:114).
class ElementalStrike : public ArmorAbility {
public:
	// Java's instance initializer (:151-153): baseChargeUse = 25f.
	ElementalStrike();

	// Java (:155-158).
	spd::String targetingPrompt() override;

	// Java (:160-163). C++ SHADOW of the non-virtual
	// ArmorAbility::targetedPos (the frozen base header; SpiritHawk.h
	// documents the same divergence for useTargeting).
	int32_t targetedPos(Char& user, int32_t dst);

	// Java (:165-243).
	void activate(items::armor::ClassArmor& armor, Hero& hero,
	              int32_t target) override;

	// Java's private helpers (:246-292, :305-380, :385-652). Public for the
	// headless test only -- see the header note. `ench` is Java's
	// Weapon.Enchantment (nullable).
	void preAttackEffect(mechanics::ConeAOE& cone, Hero& hero,
	                     items::weapon::Weapon::Enchantment* ench);
	void perCellEffect(mechanics::ConeAOE& cone,
	                   items::weapon::Weapon::Enchantment* ench);
	void perCharEffect(mechanics::ConeAOE& cone, Hero& hero,
	                   Char* primaryTarget,
	                   items::weapon::Weapon::Enchantment* ench);

	// Java (:654-669).
	spd::String desc() override;

	// Java (:676-679), declaration order.
	std::vector<Talent> talents() override;

	const messages::MessageClass* messageClass() const override;

	// Java's getClass().getName() for a concrete ability. ArmorAbility's body
	// returns the ABSTRACT base's name, so a concrete port must override it or
	// its saves would carry "...ArmorAbility" and not restore.
	const char* javaClassName() const override;

	// Java (:300): private int storedKineticDamage = 0;
	int32_t storedKineticDamage = 0;
	// Java (:382): private int oldEnemyPos;
	int32_t oldEnemyPos = 0;
};

// Java: public static class DirectedPowerTracker extends FlavourBuff
// (ElementalStrike.java:294-296).
class DirectedPowerTracker : public buffs::FlavourBuff {
public:
	DirectedPowerTracker() = default;
	~DirectedPowerTracker() override = default;

	// Java: public float enchBoost = 0f; (:295) -- NOT a save field (the Java
	// class has no store/restore).
	float enchBoost = 0.0f;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

// Java: public static class ElementalStrikeLuckyTracker extends Buff{}
// (ElementalStrike.java:298).
class ElementalStrikeLuckyTracker : public buffs::Buff {
public:
	ElementalStrikeLuckyTracker() = default;
	~ElementalStrikeLuckyTracker() override = default;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

// Java: public static class ElementalStrikeFurrowCounter extends CounterBuff
// {{revivePersists = true;}} (ElementalStrike.java:302).
class ElementalStrikeFurrowCounter : public buffs::CounterBuff {
public:
	// Java's instance initializer: { revivePersists = true; }.
	ElementalStrikeFurrowCounter();
	~ElementalStrikeFurrowCounter() override = default;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

}  // namespace duelist
}  // namespace abilities
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
