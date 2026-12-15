// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.BattleAxe (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   melee/BattleAxe.java (73 lines)
//
// PORTED: the tier-4 instance data (hitSoundPitch, ACC), max(int),
// targetingPrompt(), abilityInfo()/upgradeAbilityStat() over the real
// Messages data, and the class identity.
//
// LOUD STUB: duelistAbility() -- Mace::heavyBlowAbility is not ported (Mace
// itself is not in this tree).
//
// ASSETS: Java's `image = ItemSpriteSheet.BATTLE_AXE` and
// `hitSound = Assets.Sounds.HIT_SLASH` are unported asset constants. The image
// id stays 0 and the sound id stays empty; hitSoundPitch (0.9f) is real data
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

class BattleAxe : public MeleeWeapon {
public:
	const char* javaClassName() const override;
public:
	// Java (:31-38): the instance initializer.
	BattleAxe();

	// Java (:40-44). The using-declaration restores MeleeWeapon::max() next
	// to this max(int) (C++ hides base overloads by name).
	using MeleeWeapon::max;
	int max(int32_t lvl) override;

	// Java (:46-49).
	spd::String targetingPrompt() override;

	// Java (:51-56). LOUD STUB.
	void duelistAbility(actors::hero::Hero* hero, int32_t target) override;

	// Java (:58-66).
	spd::String abilityInfo() override;

	// Java (:68-71).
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
