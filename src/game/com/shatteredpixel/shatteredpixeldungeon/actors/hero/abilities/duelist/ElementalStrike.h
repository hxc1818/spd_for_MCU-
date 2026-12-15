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
// PORTED IN FULL (headless):
//   * ElementalStrike: baseChargeUse 25, targetingPrompt(), the desc()
//     branch that appends the equipped enchantment's "elestrike_desc" (or the
//     generic text) plus the charge cost, talents() and messageClass();
//   * DirectedPowerTracker (enchBoost field), ElementalStrikeLuckyTracker
//     (empty Buff) and ElementalStrikeFurrowCounter (revivePersists = true).
//
// LOUD, DOCUMENTED STUBS / NOT PORTED:
//   * activate() stops at Java's FIRST armor statement
//     (`armor.charge -= chargeUse(hero)`): ClassArmor is unported and never
//     dereferenced. Everything Java runs afterwards -- the Ballistica aim,
//     the ConeAOE, the weapon-enchantment lookup, the MagicMissile visuals,
//     the hero.sprite.attack callback with its enemy checks, preAttackEffect,
//     hero.attack, perCellEffect, perCharEffect, Invisibility.dispel and
//     hero.spendAndNext -- is therefore unreachable in this build and is
//     documented in the .cpp, not half-ported.
//   * the private helpers preAttackEffect/perCellEffect/perCharEffect and the
//     fields storedKineticDamage/oldEnemyPos exist only for that unreachable
//     tail, so they are not declared here.
//   * the static effectTypes map (:117-149) maps enchantment classes to
//     MagicMissile constants; MagicMissile is unported and the map is only
//     read by the visual reset loop, so it is not represented.
//   * icon() is NOT declared: Java returns the unported
//     HeroIcon.ELEMENTAL_STRIKE, so the inherited ArmorAbility::icon() loud
//     stub is the port's answer (ArmorAbility.h's own policy).
#pragma once

#include <cstdint>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/CounterBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/ArmorAbility.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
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

	// Java (:165-243). PARTIAL, see the header note.
	void activate(items::armor::ClassArmor& armor, Hero& hero,
	              int32_t target) override;

	// Java (:654-669).
	spd::String desc() override;

	// Java (:676-679), declaration order.
	std::vector<Talent> talents() override;

	const messages::MessageClass* messageClass() const override;

	// Java's getClass().getName() for a concrete ability. ArmorAbility's body
	// returns the ABSTRACT base's name, so a concrete port must override it or
	// its saves would carry "...ArmorAbility" and not restore.
	const char* javaClassName() const override;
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
