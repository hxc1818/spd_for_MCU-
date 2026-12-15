// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.Whip (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   melee/Whip.java (111 lines)
//
// PORTED: the tier-3 instance data (RCH 3 -- lots of extra reach), max(int),
// abilityInfo()/upgradeAbilityStat() over the real Messages data, and the
// class identity.
//
// LOUD STUB: duelistAbility(), whose body needs Actor::chars, Dungeon.level
// FOV/trueDistance, Hero::canAttack and the Hero sprite, plus GLog,
// throwSound(), Invisibility and the MeleeWeapon ability hooks.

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

class Whip : public MeleeWeapon {
public:
	const char* javaClassName() const override;
public:
	// Java (:39-46): the instance initializer.
	Whip();

	// Java (:48-52). The using-declaration restores MeleeWeapon::max() next
	// to this max(int) (C++ hides base overloads by name).
	using MeleeWeapon::max;
	int max(int32_t lvl) override;

	// Java (:99-106).
	spd::String abilityInfo() override;

	// Java (:108-110).
	spd::String upgradeAbilityStat(int32_t level) override;

protected:
	// Java (:54-97). LOUD STUB: see the file comment above.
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
