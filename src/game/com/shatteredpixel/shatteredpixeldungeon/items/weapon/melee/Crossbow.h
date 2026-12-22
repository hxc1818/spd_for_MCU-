// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.Crossbow (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   melee/Crossbow.java (183 lines)
//
// PORTED: the tier-4 instance data (hitSoundPitch), max(int), the dart
// min/max formulas, statsInfo() over the real Messages data, abilityInfo()/
// upgradeAbilityStat(), doUnequip()'s charged-shot cleanup, accuracyFactor()'s
// VFX actor, proc()'s elastic knockback, duelistAbility(), the class identity,
// and the nested ChargedShot buff's identity, announcement state and Messages
// chain.
//
// ASSETS: Java's `image = ItemSpriteSheet.CROSSBOW` and `hitSound =
// Assets.Sounds.HIT` are unported asset constants. The image id stays 0 and
// the sound id stays empty; hitSoundPitch (1f) is real data and is kept.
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

class Crossbow : public MeleeWeapon {
public:
	const char* javaClassName() const override;
public:
	// Java (:39-47): the instance initializer.
	Crossbow();

	// Java (:49-62). super.doUnequip() plus the charged-shot cleanup.
	bool doUnequip(actors::hero::Hero* hero, bool collect,
	               bool single) override;

	// Java (:64-82). The charged-shot check, the VFX actor and +inf.
	float accuracyFactor(actors::Char* owner,
	                     actors::Char* target) override;

	// Java (:84-107). Weapon::proc plus the elastic knockback.
	int proc(actors::Char* attacker, actors::Char* defender,
	         int damage) override;

	// Java (:109-113). The using-declaration restores MeleeWeapon::max()
	// next to this max(int) (C++ hides base overloads by name).
	using MeleeWeapon::max;
	int max(int32_t lvl) override;

	// Java (:115-131).
	int dartMin();
	int dartMin(int32_t lvl);
	int dartMax();
	int dartMax(int32_t lvl);

	// Java (:133-139).
	spd::String statsInfo() override;

	// Java (:141-153).
	void duelistAbility(actors::hero::Hero* hero, int32_t target) override;

	// Java (:155-162).
	spd::String abilityInfo() override;

	// Java (:164-167): Integer.toString(3+level).
	spd::String upgradeAbilityStat(int32_t level) override;

	// Java (:169-181): public static class ChargedShot extends Buff.
	// Defined in the .cpp (out of line because its Buff base must be
	// complete); its icon constant is documented there.
	class ChargedShot;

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
