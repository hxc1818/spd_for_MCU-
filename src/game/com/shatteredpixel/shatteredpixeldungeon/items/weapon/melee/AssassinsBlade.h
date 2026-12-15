// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.AssassinsBlade (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   melee/AssassinsBlade.java (96 lines)
//
// PORTED: the tier-4 instance data (hitSoundPitch), max(int),
// targetingPrompt(), useTargeting(), abilityInfo()/upgradeAbilityStat() over
// the real Messages data, the duelistAbility() delegate into the ported
// Dagger::sneakAbility stub, and the class identity.
//
// LOUD STUBS: the surprise branch of damageRoll() -- Hero::attackTarget() and
// Mob::surprisedBy() exist, but Hero::heroDamageIntRange() (ThirteenLeafClover)
// does not, so the branch cannot produce a damage value; Dagger::sneakAbility
// is itself a loud stub (Hero, PathFinder, Dungeon, GameScene, effects).
//
// ASSETS: Java's `image = ItemSpriteSheet.ASSASSINS_BLADE` and
// `hitSound = Assets.Sounds.HIT_STAB` are unported asset constants. The image
// id stays 0 and the sound id stays empty; hitSoundPitch (0.9f) is real data
// and is kept.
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

class AssassinsBlade : public MeleeWeapon {
public:
	const char* javaClassName() const override;
public:
	// Java (:33-39): the instance initializer.
	AssassinsBlade();

	// Java (:41-45). The using-declaration restores MeleeWeapon::max() next
	// to this max(int) (C++ hides base overloads by name).
	using MeleeWeapon::max;
	int max(int32_t lvl) override;

	// Java (:47-66). The surprise branch is a loud stub; the fallback is
	// MeleeWeapon::damageRoll.
	int damageRoll(actors::Char* owner) override;

	// Java (:68-71).
	spd::String targetingPrompt() override;

	// Java (:73-75).
	bool useTargeting() override;

	// Java (:77-80).
	void duelistAbility(actors::hero::Hero* hero, int32_t target) override;

	// Java (:82-89).
	spd::String abilityInfo() override;

	// Java (:91-94): Integer.toString(2+level).
	spd::String upgradeAbilityStat(int32_t level) override;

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
