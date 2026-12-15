// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.Sword (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   melee/Sword.java (152 lines)
//
// PORTED: the tier-3 instance data, baseChargeUse()'s charge decision,
// targetingPrompt(), abilityInfo()/upgradeAbilityStat() over the real Messages
// data, and the class identity. max(int) is not overridden, so MeleeWeapon's
// formula is inherited.
//
// LOUD STUB: duelistAbility() computes Java's damage boost and delegates to
// cleaveAbility(), whose body needs Hero, Actor, Dungeon, GLog,
// AttackIndicator, Callback, Sample, Invisibility, the nested CleaveTracker
// FlavourBuff and the MeleeWeapon ability hooks. The nested CleaveTracker is
// NOT ported; the registry keeps its stub. baseChargeUse() keeps Java's
// exact-class buff test by name (it never matches until CleaveTracker exists).

#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/MeleeWeapon.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace weapon {
namespace melee {

class Sword : public MeleeWeapon {
public:
	const char* javaClassName() const override;
public:
	// Java (:42-48): the instance initializer.
	Sword();

	// Java (:59-62). The key resolves to meleeweapon.prompt through the chain.
	spd::String targetingPrompt() override;

	// Java (:71-79).
	spd::String abilityInfo() override;

	// Java (:81-84).
	spd::String upgradeAbilityStat(int32_t level) override;

	// Java (:86-133). LOUD STUB. Java's `Integer target` is nullable;
	// passing a value here means "target selected" (the stub aborts anyway).
	static void cleaveAbility(actors::hero::Hero* hero, int32_t target,
	                          float dmgMulti, int dmgBoost,
	                          MeleeWeapon& wep);

protected:
	// Java (:50-57).
	int baseChargeUse(actors::hero::Hero* hero, actors::Char* target) override;

	// Java (:64-69).
	void duelistAbility(actors::hero::Hero* hero, int32_t target) override;

public:
	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace melee
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
