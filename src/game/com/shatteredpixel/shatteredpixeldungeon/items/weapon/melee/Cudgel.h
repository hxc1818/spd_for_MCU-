// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.Cudgel (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   melee/Cudgel.java (75 lines)
//
// PORTED: the tier-1 instance data (hitSoundPitch, ACC, bones), max(int),
// targetingPrompt(), abilityInfo()/upgradeAbilityStat() over the real
// Messages data, and the class identity.
//
// LOUD STUB: duelistAbility() -- Mace::heavyBlowAbility is not ported (Mace
// itself is not in this tree).
//
// ASSETS: Java's `image = ItemSpriteSheet.CUDGEL` and
// `hitSound = Assets.Sounds.HIT_CRUSH` are unported asset constants. The image
// id stays 0 and the sound id stays empty; hitSoundPitch (1.2f) is real data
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

class Cudgel : public MeleeWeapon {
public:
	const char* javaClassName() const override;
public:
	// Java (:31-40): the instance initializer.
	Cudgel();

	// Java (:42-46). The using-declaration restores MeleeWeapon::max() next
	// to this max(int) (C++ hides base overloads by name).
	using MeleeWeapon::max;
	int max(int32_t lvl) override;

	// Java (:48-51).
	spd::String targetingPrompt() override;

	// Java (:53-58). LOUD STUB.
	void duelistAbility(actors::hero::Hero* hero, int32_t target) override;

	// Java (:60-68).
	spd::String abilityInfo() override;

	// Java (:70-73).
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
