// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// missiles.ForceCube (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   missiles/ForceCube.java (145 lines)
//
// PORTED:
//   * the instance initialiser's data (:45-52): tier = 5, baseUses = 5,
//     sticky = false;
//   * hitSound() (:54-57): deliberately silent, it never hits enemies
//     directly -- an empty override;
//   * castDelay() (:59-67): the pit/empty-cell fast path over the ported
//     Dungeon.level.pit and Actor.findChar, else MissileWeapon's delay;
//   * proc() (:69-76): the half-damage-to-self-and-allies arithmetic is real
//     (Char.alignment); the super call is MissileWeapon::proc, a loud stub.
//
// LOUD STUB: onThrow() (:78-144). The pit branch calls MissileWeapon's own
// stub. Everywhere else the base rangedHit() is a loud stub, so the cell
// press, the neighbour target collection and sort, Hero.shoot, the
// Badges/GLog death path, the Sniper's-mark actor, WandOfBlastWave and Sample
// that follow are unreachable today; the method aborts naming them after
// restoring the parent reference.
//
// ASSETS: image = ItemSpriteSheet.FORCE_CUBE is an unported asset constant;
// image_ stays 0. Java sets no hitSound/hitSoundPitch for this class, so the
// base defaults are already Java's.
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

class ForceCube : public MissileWeapon {
public:
	// Java (:45-52): the instance initialiser.
	ForceCube();

	// Java (:54-57): no hitsound.
	void hitSound(float pitch) override;

	// Java (:59-67).
	float castDelay(actors::Char* user, int32_t cell) override;

	// Java (:69-76).
	int proc(actors::Char* attacker, actors::Char* defender,
	         int damage) override;

	// Java (:78-144). LOUD STUB after the base rangedHit() -- see the header
	// note.
	void onThrow(int32_t cell) override;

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
