// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// missiles.darts.BlindingDart (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   missiles/darts/BlindingDart.java (46 lines).
//
// PORTED: proc() (:36-45) -- blind the defender for Blindness.DURATION,
// except when a charged shot is being processed and attacker/defender are on
// the same side; then the normal super chain runs.
//
// The super chain ends in MissileWeapon::proc(), a loud stub in this tree, so
// a proc call aborts there after the buff has been applied -- exactly what the
// Java order does up to the unported part.
//
// ASSETS: `image = ItemSpriteSheet.BLINDING_DART` is an unported asset id;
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

class BlindingDart : public TippedDart {
public:
	BlindingDart();
	~BlindingDart() override = default;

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
