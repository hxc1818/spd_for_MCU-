// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.Sai (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   melee/Sai.java (221 lines)
//
// PORTED: the tier-3 instance data (DLY 0.5 -- 2x speed), max(int),
// targetingPrompt(), abilityInfo()/upgradeAbilityStat() over the real Messages
// data, and the class identity.
//
// LOUD STUB: duelistAbility() computes Java's damage boost and delegates to
// comboStrikeAbility(), whose body needs Hero, Actor, Dungeon, GLog,
// AttackIndicator, Callback, Sample, Invisibility, the nested
// ComboStrikeTracker Buff and the MeleeWeapon ability hooks. The nested
// ComboStrikeTracker is NOT ported; the registry keeps its stub.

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

	// Java (:85-131). LOUD STUB. Java's `Integer target` is nullable;
	// passing a value here means "target selected" (the stub aborts anyway).
	static void comboStrikeAbility(actors::hero::Hero* hero, int32_t target,
	                               float multiPerHit, int boostPerHit,
	                               MeleeWeapon& wep);

protected:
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
