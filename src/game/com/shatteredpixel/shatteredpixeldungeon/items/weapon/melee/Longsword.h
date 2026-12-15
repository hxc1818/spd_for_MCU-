// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.Longsword (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   melee/Longsword.java (75 lines)
//
// PORTED: the tier-4 instance data, baseChargeUse()'s charge decision,
// targetingPrompt(), abilityInfo()/upgradeAbilityStat() over the real Messages
// data, and the class identity.
//
// LOUD STUB: duelistAbility() delegates to Sword::cleaveAbility, which is a
// loud stub (Hero, Actor, Dungeon, AttackIndicator, Invisibility, Sample and
// Sword.CleaveTracker are unported). baseChargeUse() keeps Java's exact-class
// buff test by name, so it stays faithful (and simply never matches) until
// CleaveTracker exists -- the WornShortsword precedent.
//
// ASSETS: Java's `image = ItemSpriteSheet.LONGSWORD` and
// `hitSound = Assets.Sounds.HIT_SLASH` are unported asset constants. The image
// id stays 0 and the sound id stays empty; hitSoundPitch (1f) is real data and
// is kept.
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

class Longsword : public MeleeWeapon {
public:
	const char* javaClassName() const override;
public:
	// Java (:32-38): the instance initializer.
	Longsword();

	// Java (:49-53). The key resolves to meleeweapon.prompt through the chain.
	spd::String targetingPrompt() override;

	// Java (:61-69).
	spd::String abilityInfo() override;

	// Java (:71-74).
	spd::String upgradeAbilityStat(int32_t level) override;

protected:
	// Java (:40-48). The Sword.CleaveTracker branch is name-tested; see the
	// file comment above.
	int baseChargeUse(actors::hero::Hero* hero, actors::Char* target) override;

	// Java (:54-59). LOUD STUB: Sword.cleaveAbility is unported.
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
