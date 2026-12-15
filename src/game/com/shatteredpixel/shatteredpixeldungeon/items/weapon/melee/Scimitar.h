// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.Scimitar (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   melee/Scimitar.java (91 lines)
//
// PORTED: the tier-3 instance data (DLY 0.8 -- 1.25x speed), max(int),
// abilityInfo()/upgradeAbilityStat() over the real Messages data, and the
// class identity.
//
// LOUD STUB: duelistAbility(), whose body needs the nested SwordDance
// FlavourBuff, the Hero sprite and MeleeWeapon::beforeAbilityUsed/
// afterAbilityUsed. The nested SwordDance buff is NOT ported (its
// BuffIndicator icon is a UI constant); the registry keeps its stub.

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

class Scimitar : public MeleeWeapon {
public:
	const char* javaClassName() const override;
public:
	// Java (:34-41): the instance initializer.
	Scimitar();

	// Java (:43-47). The using-declaration restores MeleeWeapon::max() next
	// to this max(int) (C++ hides base overloads by name).
	using MeleeWeapon::max;
	int max(int32_t lvl) override;

	// Java (:59-66).
	spd::String abilityInfo() override;

	// Java (:68-71).
	spd::String upgradeAbilityStat(int32_t level) override;

protected:
	// Java (:49-57). LOUD STUB: SwordDance, Hero sprite and the ability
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
