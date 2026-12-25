// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.RoundShield (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   melee/RoundShield.java (143 lines)
//
// PORTED: the tier-3 instance data, max(int), defenseFactor()/DRMax(),
// statsInfo() over the real Messages data, abilityInfo()/
// upgradeAbilityStat(), and the class identity.
//
// PORTED: the nested GuardTracker FlavourBuff (its "blocked" save key
// included), so the registry no longer needs a stub for it. tintIcon() stays
// unported: watabou::noosa::Image has no tint()/resetColor() in this port.
//
// PORTED: guardAbility() over GuardTracker and the ability hooks.

#pragma once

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

class RoundShield : public MeleeWeapon {
public:
	const char* javaClassName() const override;
public:
	// Java (:38-44): the instance initializer.
	RoundShield();

	// Java (:46-50). The using-declaration restores MeleeWeapon::max() next
	// to this max(int) (C++ hides base overloads by name).
	using MeleeWeapon::max;
	int max(int32_t lvl) override;

	// Java (:52-55).
	int defenseFactor(actors::Char* owner) override;

	// Java (:57-59).
	int DRMax();
	// Java (:61-64): 4 extra defence, plus 1 per level.
	int DRMax(int32_t lvl);

	// Java (:66-72).
	spd::String statsInfo() override;

	// Java (:79-86).
	spd::String abilityInfo() override;

	// Java (:88-91).
	spd::String upgradeAbilityStat(int32_t level) override;

	// Java (:93-99).
	static void guardAbility(actors::hero::Hero* hero, int32_t duration,
	                         MeleeWeapon& wep);

	// Java (:101-143): public static class GuardTracker extends FlavourBuff.
	// Defined out of line in RoundShield.cpp.
	class GuardTracker;

	// Java Hero.defenseVerb (:628-633): set GuardTracker.hasBlocked, refresh the
	// indicator, play HIT_PARRY and return GuardTracker's "guarded" message.
	// GuardTracker is complete only in RoundShield.cpp, so the whole branch
	// lives there; `guard` is the hero's attached GuardTracker buff.
	static spd::String guardDefenseVerb(actors::buffs::Buff& guard);

	// Java Invisibility.dispel (:116-119): detach the hero's GuardTracker if
	// it has already blocked an attack.
	static void dispelGuard(actors::buffs::Buff& guard);

protected:
	// Java (:74-77).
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
