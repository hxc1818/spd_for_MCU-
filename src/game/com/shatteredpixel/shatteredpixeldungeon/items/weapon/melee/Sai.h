// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.Sai (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   melee/Sai.java (221 lines)
//
// PORTED: the tier-3 instance data (DLY 0.5 -- 2x speed), max(int),
// targetingPrompt(), abilityInfo()/upgradeAbilityStat() over the real Messages
// data, the nested ComboStrikeTracker Buff (:133-219, registered under its JVM
// binary name in the .cpp), and comboStrikeAbility()'s target validation,
// tracker consumption and attack resolution.
//
// SEAMS (documented at each site in the .cpp): the hero sprite attack
// animation is inlined (no sprite in the headless port), and
// MeleeWeapon::beforeAbilityUsed/afterAbilityUsed/onAbilityKill are loud
// stubs in MeleeWeapon.cpp, so those three hooks stay documented TODOs.
// The `Buff.affect(this, ComboStrikeTracker.class).addHit(...)` calls live in
// Hero.cpp (Hero.java:493, :2388), which another worker owns.

#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/MeleeWeapon.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace weapon {
namespace melee {

class Sai : public MeleeWeapon {
public:
	const char* javaClassName() const override;
public:
	// Java (:44-51): the instance initializer.
	Sai();

	// Java (:53-57). The using-declaration restores MeleeWeapon::max() next
	// to this max(int) (C++ hides base overloads by name).
	using MeleeWeapon::max;
	int max(int32_t lvl) override;

	// Java (:59-62). The key resolves to meleeweapon.prompt through the chain.
	spd::String targetingPrompt() override;

	// Java (:71-79).
	spd::String abilityInfo() override;

	// Java (:81-83).
	spd::String upgradeAbilityStat(int32_t level) override;

	// Java (:85-131). Java's `Integer target` is nullable; the port's target
	// is a plain int, so "no target selected" has no C++ spelling and every
	// call is a selected target (documented in the .cpp).
	static void comboStrikeAbility(actors::hero::Hero* hero, int32_t target,
	                               float multiPerHit, int boostPerHit,
	                               MeleeWeapon& wep);

	// Java (:133-219): public static class ComboStrikeTracker extends Buff --
	// the Duelist's Sai/Gloves/Gauntlet hit streak. Declared first so the
	// definition below can name it; defined after this class. Static member
	// class (no outer reference), registered under its JVM binary name.
	class ComboStrikeTracker;

protected:
	// Java (:64-69).
	void duelistAbility(actors::hero::Hero* hero, int32_t target) override;

public:
	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

// Java (:133-219). Out of line like MissileWeapon::PlaceHolder: a nested class
// is defined next to (not inside) its owner.
class Sai::ComboStrikeTracker : public actors::buffs::Buff {
public:
	ComboStrikeTracker();

	// Java: public static int DURATION = 5; (:139) -- mutable in Java, so an
	// inline static rather than a constexpr (nothing in the tree mutates it).
	inline static int32_t DURATION = 5;

	// Java: public int hits = 0; (:142)
	int32_t hits = 0;

	// Java (:144-156): DUEL_COMBO while a Sai/Gloves/Gauntlet is equipped,
	// else NONE.
	int32_t icon() override;

	// Java (:158-166): tick down, detach at zero.
	bool act() override;

	// Java (:168-183).
	void addHit(actors::Char& enemy);

	// Java (:185-198).
	float iconFadePercent() override;
	spd::String iconTextDisplay() override;
	spd::String desc() override;

	// Java: public static String RECENT_HITS = "recent_hits"; (:202)
	static constexpr const char* RECENT_HITS = "recent_hits";

	// Java (:204-218).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// -fno-rtti / Messages seams (see Item.h).
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;

private:
	// Java (:140-141): private float comboTime = 0f; private float
	// initialTime = 5f;
	float comboTime = 0.0f;
	float initialTime = 5.0f;
};

}  // namespace melee
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
