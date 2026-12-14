// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.WornShortsword (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   melee/WornShortsword.java (78 lines)
//
// PORTED: the tier-1 instance data, targetingPrompt(), baseChargeUse()'s
// charge decision, abilityInfo()/upgradeAbilityStat() over the real Messages
// data, and the class identity.
//
// LOUD STUB: duelistAbility(), because it calls Sword.cleaveAbility and
// Sword.CleaveTracker, which are not ported. baseChargeUse() keeps Java's
// exact-class buff test by name, so it stays faithful (and simply never
// matches) until CleaveTracker exists.
//
// ASSETS: Java's `image = ItemSpriteSheet.WORN_SHORTSWORD` and
// `hitSound = Assets.Sounds.HIT_SLASH` are unported asset constants. The image
// id stays 0 and the sound id stays empty; hitSoundPitch (1.1f) is real data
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

class WornShortsword : public MeleeWeapon {
public:
	const char* javaClassName() const override;
public:
	// Java (:32-40): the instance initializer.
	WornShortsword();

	// Java (:51-54).
	spd::String targetingPrompt() override;

	// Java (:63-71).
	spd::String abilityInfo() override;

	// Java (:73-76).
	spd::String upgradeAbilityStat(int32_t level) override;

protected:
	// Java (:42-49). The Sword.CleaveTracker branch is name-tested; see the
	// file comment above.
	int baseChargeUse(actors::hero::Hero* hero,
	                  actors::Char* target) override;

	// Java (:56-61). LOUD STUB: Sword.cleaveAbility is unported.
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
