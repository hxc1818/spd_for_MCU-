// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.Quarterstaff (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   melee/Quarterstaff.java (96 lines)
//
// PORTED: the tier-2 instance data, max(int), defenseFactor() (2 extra
// defence), abilityInfo()/upgradeAbilityStat() over the real Messages data,
// and the class identity.
//
// PORTED: the nested DefensiveStance FlavourBuff, so the registry no longer
// needs a stub for it.
//
// LOUD STUB: duelistAbility(), whose body needs the Hero sprite and
// MeleeWeapon::beforeAbilityUsed/afterAbilityUsed.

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

class Quarterstaff : public MeleeWeapon {
public:
	const char* javaClassName() const override;
public:
	// Java (:35-41): the instance initializer.
	Quarterstaff();

	// Java (:43-47). The using-declaration restores MeleeWeapon::max() next
	// to this max(int) (C++ hides base overloads by name).
	using MeleeWeapon::max;
	int max(int32_t lvl) override;

	// Java (:49-52): 2 extra defence.
	int defenseFactor(actors::Char* owner) override;

	// Java (:64-71).
	spd::String abilityInfo() override;

	// Java (:73-76).
	spd::String upgradeAbilityStat(int32_t level) override;

	// Java (:78-94): public static class DefensiveStance extends
	// FlavourBuff. Defined out of line in Quarterstaff.cpp.
	class DefensiveStance;

protected:
	// Java (:54-62). LOUD STUB: DefensiveStance, Hero sprite and the ability
	// hooks are unported.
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
