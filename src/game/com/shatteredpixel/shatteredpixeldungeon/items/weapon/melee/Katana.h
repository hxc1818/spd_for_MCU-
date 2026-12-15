// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.Katana (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   melee/Katana.java (78 lines)
//
// PORTED: the tier-4 instance data (hitSoundPitch), max(int),
// defenseFactor() (a flat 3), targetingPrompt(),
// abilityInfo()/upgradeAbilityStat() over the real Messages data, the
// duelistAbility() delegate into the ported Rapier::lungeAbility stub, and the
// class identity.
//
// LOUD STUB: Rapier::lungeAbility (Hero, Actor, Dungeon, Door, PathFinder,
// GameScene, AttackIndicator, Invisibility, Sample, Charger).
//
// ASSETS: Java's `image = ItemSpriteSheet.KATANA` and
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

class Katana : public MeleeWeapon {
public:
	const char* javaClassName() const override;
public:
	// Java (:32-38): the instance initializer.
	Katana();

	// Java (:40-44). The using-declaration restores MeleeWeapon::max() next
	// to this max(int) (C++ hides base overloads by name).
	using MeleeWeapon::max;
	int max(int32_t lvl) override;

	// Java (:46-49): 3 extra defence.
	int defenseFactor(actors::Char* owner) override;

	// Java (:51-54).
	spd::String targetingPrompt() override;

	// Java (:56-61).
	void duelistAbility(actors::hero::Hero* hero, int32_t target) override;

	// Java (:63-71).
	spd::String abilityInfo() override;

	// Java (:73-76).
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
