// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.Greatsword (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   melee/Greatsword.java (76 lines)
//
// PORTED: the tier-5 instance data (hitSoundPitch), targetingPrompt(),
// baseChargeUse()'s charge decision, abilityInfo()/upgradeAbilityStat() over
// the real Messages data, and the class identity. Greatsword does not
// override max(int), so MeleeWeapon's tier formula is inherited.
//
// LOUD STUB: duelistAbility() -- Sword::cleaveAbility and the nested
// Sword.CleaveTracker are not ported (Sword itself is not in this tree).
// baseChargeUse() keeps Java's exact-class buff test by name, so it stays
// faithful (and simply never matches) until CleaveTracker exists.
//
// ASSETS: Java's `image = ItemSpriteSheet.GREATSWORD` and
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

class Greatsword : public MeleeWeapon {
public:
	const char* javaClassName() const override;
public:
	// Java (:32-38): the instance initializer.
	Greatsword();

	// Java (:40-47). The CleaveTracker branch is name-tested; see the file
	// comment above.
	int baseChargeUse(actors::hero::Hero* hero,
	                  actors::Char* target) override;

	// Java (:49-52).
	spd::String targetingPrompt() override;

	// Java (:54-59). LOUD STUB.
	void duelistAbility(actors::hero::Hero* hero, int32_t target) override;

	// Java (:61-69).
	spd::String abilityInfo() override;

	// Java (:71-74).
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
