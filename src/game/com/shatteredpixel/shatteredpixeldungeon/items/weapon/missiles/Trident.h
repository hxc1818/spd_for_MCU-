// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// missiles.Trident (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   missiles/Trident.java (37 lines)
//
// PORTED: the instance initialiser's data (:29-35) -- tier = 5 and
// hitSoundPitch = 0.9f. Trident declares no methods and no fields of its own,
// so everything else is inherited from MissileWeapon (whose loud stubs are
// documented in MissileWeapon.h).
//
// ASSETS: Java's `image = ItemSpriteSheet.TRIDENT` and
// `hitSound = Assets.Sounds.HIT_SLASH` are unported asset constants. The image
// id stays 0 and the sound id stays empty (KindOfWeapon's Assets note);
// hitSoundPitch (0.9f) is real data and is kept. This is an asset-layer gap,
// not a gameplay one.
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

class Trident : public MissileWeapon {
public:
	// Java (:29-35): the instance initialiser.
	Trident();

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
