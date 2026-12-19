// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.Crossbow (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   melee/Crossbow.java (183 lines)
//
// PORTED: the tier-4 instance data (hitSoundPitch), max(int), the dart
// min/max formulas, statsInfo() over the real Messages data, abilityInfo()/
// upgradeAbilityStat(), the class identity, and the nested ChargedShot buff's
// identity, announcement state and Messages chain.
//
// LOUD STUBS: doUnequip()'s charged-shot cleanup (Hero::belongings),
// accuracyFactor()'s VFX actor scheduling (Actor, Hero, onAbilityKill),
// proc()'s elastic knockback (Ballistica, WandOfBlastWave) and
// duelistAbility() (GLog, before/afterAbilityUsed, Buff, Hero sprite).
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

	// Java (:49-62). PARTIAL: super.doUnequip() is ported (Wave 58); the
	// charged-shot cleanup after it is the remaining loud stub.
	bool doUnequip(actors::hero::Hero* hero, bool collect,
	               bool single) override;

	// Java (:64-82). PARTIAL: the charged-shot check and the +inf decision
	// are kept; scheduling the VFX actor is a loud stub.
	float accuracyFactor(actors::Char* owner,
	                     actors::Char* target) override;

	// Java (:84-107). LOUD STUB: Weapon::proc is a stub and the elastic
	// knockback needs Ballistica/WandOfBlastWave.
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

	// Java (:141-153). LOUD STUB.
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
