// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.Glaive (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   melee/Glaive.java (74 lines)
//
// PORTED: the tier-5 instance data (hitSoundPitch, DLY, RCH), max(int),
// targetingPrompt(), abilityInfo()/upgradeAbilityStat() over the real
// Messages data, and the class identity.
//
// LOUD STUB: duelistAbility() -- Spear::spikeAbility is not ported (Spear
// itself is not in this tree).
//
// ASSETS: Java's `image = ItemSpriteSheet.GLAIVE` and
// `hitSound = Assets.Sounds.HIT_SLASH` are unported asset constants. The image
// id stays 0 and the sound id stays empty; hitSoundPitch (0.8f) is real data
// and is kept.
//
// REGISTRATION: SPD_REGISTER_CLASS lives in this class's .cpp (moved out of
// the retired generated registry file); MeleeWeapon.cpp keeps the translation
// unit in the static-library link with its kLink anchors.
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

class Glaive : public MeleeWeapon {
public:
	const char* javaClassName() const override;
public:
	// Java (:31-39): the instance initializer.
	Glaive();

	// Java (:41-45). The using-declaration restores MeleeWeapon::max() next
	// to this max(int) (C++ hides base overloads by name).
	using MeleeWeapon::max;
	int max(int32_t lvl) override;

	// Java (:47-50).
	spd::String targetingPrompt() override;

	// Java (:52-57). LOUD STUB.
	void duelistAbility(actors::hero::Hero* hero, int32_t target) override;

	// Java (:59-62).
	spd::String upgradeAbilityStat(int32_t level) override;

	// Java (:64-72).
	spd::String abilityInfo() override;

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
