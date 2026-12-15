// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.Mace (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   melee/Mace.java (131 lines)
//
// PORTED: the tier-3 instance data (ACC 1.28), max(int),
// targetingPrompt(), abilityInfo()/upgradeAbilityStat() over the real Messages
// data, and the class identity.
//
// LOUD STUB: duelistAbility() computes Java's damage boost and delegates to
// heavyBlowAbility(), whose body needs Hero, Actor, Dungeon, GLog,
// AttackIndicator, Callback, Sample, Daze, Invisibility and the MeleeWeapon
// ability hooks.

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

class Mace : public MeleeWeapon {
public:
	const char* javaClassName() const override;
public:
	// Java (:42-49): the instance initializer.
	Mace();

	// Java (:51-55). The using-declaration restores MeleeWeapon::max() next
	// to this max(int) (C++ hides base overloads by name).
	using MeleeWeapon::max;
	int max(int32_t lvl) override;

	// Java (:57-60). The key resolves to meleeweapon.prompt through the chain.
	spd::String targetingPrompt() override;

	// Java (:69-77).
	spd::String abilityInfo() override;

	// Java (:79-82).
	spd::String upgradeAbilityStat(int32_t level) override;

	// Java (:84-129). LOUD STUB. Java's `Integer target` is nullable; passing
	// a value here means "target selected" (the stub aborts anyway).
	static void heavyBlowAbility(actors::hero::Hero* hero, int32_t target,
	                             float dmgMulti, int dmgBoost,
	                             MeleeWeapon& wep);

protected:
	// Java (:62-67).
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
