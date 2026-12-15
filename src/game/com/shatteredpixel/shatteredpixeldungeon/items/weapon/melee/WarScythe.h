// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.WarScythe (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   melee/WarScythe.java (73 lines)
//
// PORTED: the tier-5 instance data (ACC 0.8 -- 20% accuracy penalty),
// max(int), targetingPrompt(), abilityInfo()/upgradeAbilityStat() over the
// real Messages data, and the class identity.
//
// LOUD STUB: duelistAbility() computes Java's bleed amount and delegates to
// Sickle::harvestAbility, which is a loud stub in this wave.
//
// REGISTRATION: the temporary generated file
// (generated_melee_weapons.generated.cpp) already registers this class.
// Integration moves that registration here after this wave merges, so this
// port deliberately has no SPD_REGISTER_CLASS.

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

class WarScythe : public MeleeWeapon {
public:
	const char* javaClassName() const override;
public:
	// Java (:31-38): the instance initializer.
	WarScythe();

	// Java (:40-44). The using-declaration restores MeleeWeapon::max() next
	// to this max(int) (C++ hides base overloads by name).
	using MeleeWeapon::max;
	int max(int32_t lvl) override;

	// Java (:46-49). The key resolves to meleeweapon.prompt through the chain.
	spd::String targetingPrompt() override;

	// Java (:59-66).
	spd::String abilityInfo() override;

	// Java (:68-71).
	spd::String upgradeAbilityStat(int32_t level) override;

protected:
	// Java (:51-56).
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
