// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// missiles.Kunai (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   missiles/Kunai.java (73 lines)
//
// PORTED:
//   * the instance initialiser's data (:34-41): tier = 3, baseUses = 8 and
//     hitSoundPitch = 1.1f;
//   * max(int) (:43-47): 4*tier + tier*lvl, with the using-declaration that
//     keeps MissileWeapon::max() visible.
//
// LOUD STUB: the hero branch of damageRoll() (:49-71). It needs
// `enemy instanceof Mob` (Char has no isInstanceOf() seam in this port),
// Hero.heroDamageIntRange, the Momentum buff and
// Talent.PROJECTILE_MOMENTUM. The non-hero path is MissileWeapon's real
// damageRoll; a Hero owner aborts either way because the fallback also
// refuses a Hero through KindOfWeapon::damageRoll (heroDamageIntRange), so
// nothing is silently skipped. Same shape as ThrowingKnife.
//
// ASSETS: image = ItemSpriteSheet.KUNAI and hitSound = Assets.Sounds.HIT_STAB
// are unported asset constants; image_ stays 0 and hitSound_ stays empty.
// hitSoundPitch (1.1f) is kept.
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

class Kunai : public MissileWeapon {
public:
	// Java (:34-41): the instance initialiser.
	Kunai();

	// Java (:43-47).
	using MissileWeapon::max;
	int max(int32_t lvl) override;

	// Java (:49-71). The hero branch is a loud stub; the fallback is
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
