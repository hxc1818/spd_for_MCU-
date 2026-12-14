// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.Rapier (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   melee/Rapier.java (178 lines)
//
// PORTED: the tier-1 instance data (including hitSoundPitch), max(int),
// defenseFactor(), targetingPrompt(), abilityInfo()/upgradeAbilityStat() over
// the real Messages data, and the class identity. DLY is left at Weapon's
// default of 1, exactly as Java leaves it (Rapier.java never assigns it).
// baseChargeUse() is not overridden by Rapier, so it stays the inherited 1.
//
// LOUD STUB: duelistAbility()'s lunge, the static lungeAbility() helper. It
// needs Hero movement/attack, Dungeon.level, Actor, PathFinder, Door,
// AttackIndicator, Invisibility, Sample and the Charger buff, none of which
// are ported. duelistAbility() still performs Java's damage-boost arithmetic
// and then delegates to the stub.
//
// ASSETS: Java's `image = ItemSpriteSheet.RAPIER` and
// `hitSound = Assets.Sounds.HIT_SLASH` are unported asset constants. The image
// id stays 0 and the sound id stays empty; hitSoundPitch (1.3f) is real data
// and is kept. This is an asset-layer gap, not a gameplay one.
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

class Rapier : public MeleeWeapon {
public:
	const char* javaClassName() const override;
public:
	// Java (:44-52): the instance initializer.
	Rapier();

	// Java (:54-58). The using-declaration restores MeleeWeapon::max() next
	// to this max(int) (C++ hides base overloads by name).
	using MeleeWeapon::max;
	int max(int32_t lvl) override;

	// Java (:60-63): 1 extra defence.
	int defenseFactor(actors::Char* owner) override;

	// Java (:65-68). The key resolves to meleeweapon.prompt through the chain.
	spd::String targetingPrompt() override;

	// Java (:70-75). Computes the damage boost, then lunges.
	void duelistAbility(actors::hero::Hero* hero, int32_t target) override;

	// Java (:77-85).
	spd::String abilityInfo() override;

	// Java (:87-90).
	spd::String upgradeAbilityStat(int32_t level) override;

	// Java (:92-177). LOUD STUB: the lunge itself. Java's `Integer target`
	// is nullable; passing a value here means "target selected" (the stub
	// aborts anyway).
	static void lungeAbility(actors::hero::Hero* hero, int32_t target,
	                         float dmgMulti, int32_t dmgBoost,
	                         MeleeWeapon& wep);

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
