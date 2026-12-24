// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// missiles.darts.ChillingDart (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   missiles/darts/ChillingDart.java (50 lines).
//
// PORTED: proc() (:36-49) -- prolong Chill on the defender for Chill.DURATION
// when it stands on water, 6f otherwise, except while a charged shot is being
// processed against a same-side defender; then the normal super chain runs.
//
// The super chain ends in MissileWeapon::proc(), a loud stub in this tree.
//
// ASSETS: `image = ItemSpriteSheet.CHILLING_DART` is an unported asset id;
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

class ChillingDart : public TippedDart {
public:
	ChillingDart();
	~ChillingDart() override = default;

	// Java (:36-49).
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
