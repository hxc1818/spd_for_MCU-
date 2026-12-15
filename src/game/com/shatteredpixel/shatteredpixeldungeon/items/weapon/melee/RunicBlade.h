// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.RunicBlade (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   melee/RunicBlade.java (127 lines)
//
// PORTED: the tier-4 instance data, max(int), targetingPrompt(),
// abilityInfo()/upgradeAbilityStat() over the real Messages data, and the
// class identity.
//
// LOUD STUB: duelistAbility(), whose body needs Hero, Actor, Dungeon, GLog,
// the nested RunicSlashTracker FlavourBuff, AttackIndicator, Callback, Sample,
// Invisibility and the MeleeWeapon ability hooks. The nested RunicSlashTracker
// buff is NOT ported; the registry keeps its stub.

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

class RunicBlade : public MeleeWeapon {
public:
	const char* javaClassName() const override;
public:
	// Java (:41-47): the instance initializer.
	RunicBlade();

	// Java (:52-56). The using-declaration restores MeleeWeapon::max() next
	// to this max(int) (C++ hides base overloads by name).
	using MeleeWeapon::max;
	int max(int32_t lvl) override;

	// Java (:58-61). The key resolves to meleeweapon.prompt through the chain.
	spd::String targetingPrompt() override;

	// Java (:106-113).
	spd::String abilityInfo() override;

	// Java (:115-118).
	spd::String upgradeAbilityStat(int32_t level) override;

protected:
	// Java (:63-104). LOUD STUB: see the file comment above.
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
