// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// missiles.Tomahawk (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   missiles/Tomahawk.java (95 lines)
//
// PORTED:
//   * the instance initialiser's data (:36-43): tier = 4, baseUses = 5 and
//     hitSoundPitch = 0.9f;
//   * min(int) (:45-49) and max(int) (:51-55), with the using-declarations
//     that keep MissileWeapon's no-argument overloads visible;
//   * minBleed(int) (:61-63) and maxBleed(int) (:69-71), the pure formulas;
//   * statsInfo() (:83-93): the identified branch needs minBleed()/maxBleed()
//     (LOUD STUB, see below), the typical branch is fully real.
//
// LOUD STUB: minBleed()/maxBleed() (:57-59, :65-67) call
// RingOfSharpshooting.levelDamageBonus(Dungeon.hero). RingOfSharpshooting is a
// generated identity-only stub with no levelDamageBonus helper. With no hero
// the ring bonus cannot exist, so the port treats it as 0 and uses
// buffedLvl() -- exactly MissileWeapon::min()/max()'s no-hero branch. With a
// hero it aborts naming the missing helper.
//
// PROC (:73-81): the Bleeding application is written out faithfully; its
// argument calls minBleed()/maxBleed(), so a real call aborts at the ring
// stub, and the trailing super.proc() is MissileWeapon::proc, itself a loud
// stub.
//
// ASSETS: image = ItemSpriteSheet.TOMAHAWK and hitSound = Assets.Sounds.HIT_SLASH
// are unported asset constants; image_ stays 0, hitSound_ stays empty.
// hitSoundPitch (0.9f) is kept.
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

class Tomahawk : public MissileWeapon {
public:
	// Java (:36-43): the instance initialiser.
	Tomahawk();

	// Java (:45-49).
	using MissileWeapon::min;
	int min(int32_t lvl) override;

	// Java (:51-55).
	using MissileWeapon::max;
	int max(int32_t lvl) override;

	// Java (:57-59) / (:65-67). LOUD STUB -- see the header note.
	float minBleed();
	float maxBleed();

	// Java (:61-63) / (:69-71).
	float minBleed(int32_t lvl);
	float maxBleed(int32_t lvl);

	// Java (:73-81).
	int proc(actors::Char* attacker, actors::Char* defender,
	         int damage) override;

	// Java (:83-93).
	spd::String statsInfo() override;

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
