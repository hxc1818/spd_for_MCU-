// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// missiles.ThrowingStone (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   missiles/ThrowingStone.java (45 lines)
//
// PORTED: the instance initializer (:29-39) -- tier = 1, baseUses = 5,
// sticky = false, bones = false and hitSoundPitch = 1.1f -- and value()
// (:41-44), which is half of MissileWeapon's price rounded like Java's
// Math.round(float) (floor(x + 0.5), not truncation). Everything else is
// inherited: ThrowingStone declares no fields, so MissileWeapon's save format
// stores no ThrowingStone state and a restored stone re-derives its constants
// from this constructor exactly like Java.
//
// NO LOUD STUB OF ITS OWN: the class has no behaviour beyond the initializer
// and value(); the inherited MissileWeapon stubs (throw resolution, proc, ...)
// are documented in MissileWeapon.h.
//
// ASSETS: Java's `image = ItemSpriteSheet.THROWING_STONE` and
// `hitSound = Assets.Sounds.HIT` are unported asset constants. The image id
// stays 0 and the sound id stays empty; hitSoundPitch (1.1f) is real data and
// is kept. This is an asset-layer gap, not a gameplay one.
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

class ThrowingStone : public MissileWeapon {
public:
	const char* javaClassName() const override;
public:
	// Java (:27-39): the instance initializer.
	ThrowingStone();

	// Java (:41-44): half the normal missile value.
	int value() override;

	// -fno-rtti seams (see Item.h).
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
