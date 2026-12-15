// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.Greataxe (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   melee/Greataxe.java (131 lines)
//
// PORTED: the tier-5 instance data (hitSoundPitch), max(int), STRReq(int)
// (the tier+1 requirement with the mastery-potion discount), targetingPrompt(),
// abilityInfo()/upgradeAbilityStat() over the real Messages data, and the
// class identity.
//
// LOUD STUB: duelistAbility() -- the retribution attack needs GLog, Hero
// sprite/Callback, Actor, Dungeon.level FOV, Belongings.abilityWeapon,
// AttackIndicator, Invisibility and Sample.
//
// ASSETS: Java's `image = ItemSpriteSheet.GREATAXE` and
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

class Greataxe : public MeleeWeapon {
public:
	const char* javaClassName() const override;
public:
	// Java (:39-45): the instance initializer.
	Greataxe();

	// Java (:47-51). The using-declaration restores MeleeWeapon::max() next
	// to this max(int) (C++ hides base overloads by name).
	using MeleeWeapon::max;
	int max(int32_t lvl) override;

	// Java (:53-60). The using-declaration keeps STRReq() and the static
	// STRReq(tier, lvl) visible next to this override.
	using MeleeWeapon::STRReq;
	int STRReq(int32_t lvl) override;

	// Java (:62-65).
	spd::String targetingPrompt() override;

	// Java (:67-115). LOUD STUB.
	void duelistAbility(actors::hero::Hero* hero, int32_t target) override;

	// Java (:117-125).
	spd::String abilityInfo() override;

	// Java (:127-130).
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
