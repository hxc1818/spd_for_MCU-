// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.Sickle (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   melee/Sickle.java (127 lines)
//
// PORTED: the tier-2 instance data (ACC 0.68 -- 32% accuracy penalty),
// max(int), targetingPrompt(), abilityInfo()/upgradeAbilityStat() over the
// real Messages data, and the class identity.
//
// PORTED: the nested HarvestBleedTracker FlavourBuff, so the registry no
// longer needs a stub for it.
//
// PORTED WITH SEAMS: harvestAbility() runs Java's target checks, the
// ability-weapon borrow, the AttackIndicator target, the HarvestBleedTracker
// attach, the real hero attack and its HIT_STRONG sample, Invisibility
// dispel, the turn spend and the MeleeWeapon ability hooks
// (beforeAbilityUsed/onAbilityKill/afterAbilityUsed). The sprite-attack
// callback runs inline (no sprite in the headless port).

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

class Sickle : public MeleeWeapon {
public:
	const char* javaClassName() const override;
public:
	// Java (:41-48): the instance initializer.
	Sickle();

	// Java (:50-54). The using-declaration restores MeleeWeapon::max() next
	// to this max(int) (C++ hides base overloads by name).
	using MeleeWeapon::max;
	int max(int32_t lvl) override;

	// Java (:56-59). The key resolves to meleeweapon.prompt through the chain.
	spd::String targetingPrompt() override;

	// Java (:68-76).
	spd::String abilityInfo() override;

	// Java (:78-81).
	spd::String upgradeAbilityStat(int32_t level) override;

	// Java (:125): public static class HarvestBleedTracker extends
	// FlavourBuff. Defined out of line in Sickle.cpp.
	class HarvestBleedTracker;

	// Java (:83-123). Java's `Integer target` is nullable; the port's int32_t
	// has no null value, so every call is a selected target. The sprite-attack
	// callback body runs inline in the headless port.
	static void harvestAbility(actors::hero::Hero* hero, int32_t target,
	                           float bleedMulti, int bleedBoost,
	                           MeleeWeapon& wep);

protected:
	// Java (:61-66).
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
