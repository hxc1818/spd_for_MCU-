// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// missiles.ThrowingSpear (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   missiles/ThrowingSpear.java (37 lines)
//
// PORTED: the instance initialiser's data (:29-35) -- tier = 3 and
// hitSoundPitch = 1f. ThrowingSpear declares no methods and no fields of its
// own, so everything else is inherited from MissileWeapon (whose loud stubs
// are documented in MissileWeapon.h).
//
// ASSETS: Java's `image = ItemSpriteSheet.THROWING_SPEAR` and
// `hitSound = Assets.Sounds.HIT_STAB` are unported asset constants. The image
// id stays 0 and the sound id stays empty (KindOfWeapon's Assets note);
// hitSoundPitch (1f) is real data and is kept. This is an asset-layer gap, not
// a gameplay one.
//
// The class is registered with the save registry under its JVM binary name.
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

class ThrowingSpear : public MissileWeapon {
public:
	// Java (:29-35): the instance initialiser.
	ThrowingSpear();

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
