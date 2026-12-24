// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// missiles.darts.IncendiaryDart (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   missiles/darts/IncendiaryDart.java (65 lines).
//
// PORTED:
//   * onThrow() (:40-54): when the cell holds no char (or the thrower) and is
//     flamable, seed a Fire blob of 4 and schedule it (GameScene.add is
//     Actor.add plus a VFX sprite, the BurningTrap precedent), then consume
//     one use of durability. If the dart survives, the normal MissileWeapon
//     throw path runs; if it broke, Java drops a plain Dart instead. Both
//     tails are loud stubs in this tree (MissileWeapon::onThrow, Level::drop).
//   * proc() (:56-63): ignite Burning on the defender, except while a charged
//     shot is processed against a same-side defender; then the normal super
//     chain.
//
// LINK ANCHOR: Fire is reached through the registry by name (Blob::seed), so
// this file keeps Fire.cpp.obj in the link with the volatile thunk below
// (the BurningTrap pattern) -- otherwise its SPD_REGISTER_CLASS initializer
// would never run.
//
// ASSETS: `image = ItemSpriteSheet.INCENDIARY_DART` is an unported asset id;
// image_ keeps Item's default.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/TippedDart.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace weapon {
namespace missiles {
namespace darts {

class IncendiaryDart : public TippedDart {
public:
	IncendiaryDart();
	~IncendiaryDart() override = default;

	// Java (:56-63).
	int proc(actors::Char* attacker, actors::Char* defender,
	         int damage) override;

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java (:40-54).
	void onThrow(int32_t cell) override;
};

}  // namespace darts
}  // namespace missiles
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
