// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// missiles.darts.PoisonDart (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   missiles/darts/PoisonDart.java (46 lines).
//
// PORTED: proc() (:36-45) -- set Poison on the defender to
// 4 + Dungeon.scalingDepth()/2, except while a charged shot is being processed
// against a same-side defender; then the normal super chain runs.
//
// NOTE: Dungeon::scalingDepth() is a loud stub while a hero exists (the
// AscensionChallenge branch is unported), so the poison amount is only
// computable in a hero-less world -- a property of the Dungeon port, not of
// this class.
//
// The super chain ends in MissileWeapon::proc(), a loud stub in this tree.
//
// ASSETS: `image = ItemSpriteSheet.POISON_DART` is an unported asset id;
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

class PoisonDart : public TippedDart {
public:
	PoisonDart();
	~PoisonDart() override = default;

	// Java (:36-45).
	int proc(actors::Char* attacker, actors::Char* defender,
	         int damage) override;

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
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
