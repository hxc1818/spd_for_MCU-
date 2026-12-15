// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// missiles.ThrowingHammer (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   missiles/ThrowingHammer.java (49 lines)
//
// PORTED:
//   * the instance initialiser's data (:29-37): tier = 5, baseUses = 12,
//     sticky = false and hitSoundPitch = 0.8f;
//   * pickupDelay() (:39-42): 0, picked up instantly;
//   * max(int) (:44-48): 4*tier + tier*lvl.
//
// NO LOUD STUB OF ITS OWN: the class has no other behaviour; the inherited
// MissileWeapon stubs (throw resolution, proc, ...) are documented in
// MissileWeapon.h.
//
// ASSETS: Java's `image = ItemSpriteSheet.THROWING_HAMMER` and
// `hitSound = Assets.Sounds.HIT_CRUSH` are unported asset constants. The image
// id stays 0 and the sound id stays empty (KindOfWeapon's Assets note);
// hitSoundPitch (0.8f) is real data and is kept. This is an asset-layer gap,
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

class ThrowingHammer : public MissileWeapon {
public:
	// Java (:29-37): the instance initialiser.
	ThrowingHammer();

	// Java (:39-42): picked up instantly.
	float pickupDelay() override;

	// Java (:44-48). The using-declaration restores MissileWeapon::max() next
	// to this max(int) (C++ hides base overloads by name).
	using MissileWeapon::max;
	int max(int32_t lvl) override;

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
