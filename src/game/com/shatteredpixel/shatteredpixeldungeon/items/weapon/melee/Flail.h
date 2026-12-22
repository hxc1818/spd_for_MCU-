// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.Flail (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   melee/Flail.java (195 lines)
//
// PORTED: the tier-4 instance data (hitSoundPitch, ACC), max(int),
// damageRoll()'s spin-boost arithmetic and strong-hit sound,
// accuracyFactor()'s decision tree (the VFX actor scheduling included; the
// +inf branches are kept), baseChargeUse()'s charge decision,
// abilityInfo()/upgradeAbilityStat() over the real Messages data, the nested
// SpinAbilityTracker buff (state, icon id, fade, description, save keys and
// Messages chain), duelistAbility() and the class identity.
//
// ASSETS: Java's `image = ItemSpriteSheet.FLAIL` and
// `hitSound = Assets.Sounds.HIT_CRUSH` are unported asset constants. The image
// id stays 0 and the sound id stays empty; hitSoundPitch (0.8f) is real data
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

class Flail : public MeleeWeapon {
public:
	const char* javaClassName() const override;
public:
	// Java (:41-49): the instance initializer.
	Flail();

	// Java (:51-55). The using-declaration restores MeleeWeapon::max() next
	// to this max(int) (C++ hides base overloads by name).
	using MeleeWeapon::max;
	int max(int32_t lvl) override;

	// Java (:59-65). The boost is added, the strong-hit sample plays when it
	// is nonzero, then it resets.
	int damageRoll(actors::Char* owner) override;

	// Java (:67-94).
	float accuracyFactor(actors::Char* owner,
	                     actors::Char* target) override;

	// Java (:143-194): public static class SpinAbilityTracker extends
	// FlavourBuff.
	class SpinAbilityTracker;

protected:
	// Java (:96-103).
	int baseChargeUse(actors::hero::Hero* hero,
	                  actors::Char* target) override;

	// Java (:105-127).
	void duelistAbility(actors::hero::Hero* hero, int32_t target) override;

public:
	// Java (:129-137).
	spd::String abilityInfo() override;

	// Java (:139-141).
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
