// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// missiles.ThrowingSpike (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   missiles/ThrowingSpike.java (40 lines)
//
// PORTED: the whole class. ThrowingSpike declares no methods; Java only has
// the instance initialiser (:29-38), so the port is MissileWeapon's inherited
// behaviour plus this class's field values:
//
//   tier = 1, baseUses = 12, bones = false, hitSoundPitch = 1.2f.
//
// The class is registered with the save registry under its JVM binary name.
//
// ASSETS: Java's `image = ItemSpriteSheet.THROWING_SPIKE` and
// `hitSound = Assets.Sounds.HIT_STAB` are unported asset constants. The image
// id stays 0 and the sound id stays empty (KindOfWeapon's Assets note);
// hitSoundPitch (1.2f) is real data and is kept. This is an asset-layer gap,
// not a gameplay one.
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

class ThrowingSpike : public MissileWeapon {
public:
	// Java (:29-38): the instance initialiser.
	ThrowingSpike();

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
