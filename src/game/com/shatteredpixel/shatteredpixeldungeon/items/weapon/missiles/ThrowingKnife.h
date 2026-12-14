// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// missiles.ThrowingKnife (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   missiles/ThrowingKnife.java (74 lines)
//
// PORTED:
//   * the instance initialiser's data (:34-43): tier = 1, baseUses = 5,
//     bones = false, hitSoundPitch = 1.2f. Everything else in the block is an
//     unported asset id (see ASSETS below) or inherited from MissileWeapon.
//   * max(int) (:45-49): 6*tier + (tier == 1 ? 2*lvl : tier*lvl).
//
// LOUD STUB: the hero branch of damageRoll() (:51-73). Java's condition is
// `enemy instanceof Mob && ((Mob) enemy).surprisedBy(hero)`. Hero's
// attackTarget() and Mob's surprisedBy() ARE ported, but this port has no
// -fno-rtti stand-in for `instanceof Mob` on Char (only Buff/Item carry
// isInstanceOf -- Talent.cpp documents the identical gap at SUCKER_PUNCH).
// The body also needs Hero.heroDamageIntRange (Hero.java:713, not ported:
// Hero.cpp refuses it) and the Momentum buff (actors.buffs.Momentum is not
// ported). The branch therefore aborts naming all three; the non-hero path is
// MissileWeapon's real damageRoll. A Hero owner aborts either way, since the
// non-surprise fallback MissileWeapon::damageRoll also refuses a Hero through
// KindOfWeapon::damageRoll (heroDamageIntRange), so nothing is silently
// skipped.
//
// ASSETS: Java's `image = ItemSpriteSheet.THROWING_KNIFE` and
// `hitSound = Assets.Sounds.HIT_SLASH` are unported asset constants. The image
// id stays 0 and the sound id stays empty; hitSoundPitch (1.2f) is real data
// and is kept. This is an asset-layer gap, not a gameplay one.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/MissileWeapon.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace weapon {
namespace missiles {

class ThrowingKnife : public MissileWeapon {
public:
	// Java (:34-43): the instance initialiser.
	ThrowingKnife();

	// Java (:45-49). The using-declaration restores MissileWeapon::max() next
	// to this max(int) (C++ hides base overloads by name).
	using MissileWeapon::max;
	int max(int32_t lvl) override;

	// Java (:51-73). The hero branch is a loud stub; the fallback is
	// MissileWeapon::damageRoll.
	int damageRoll(actors::Char* owner) override;

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace missiles
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
