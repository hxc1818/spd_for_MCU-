// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// missiles.darts.AdrenalineDart (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   missiles/darts/AdrenalineDart.java (61 lines).
//
// PORTED:
//   * damageRoll() (:37-45): a hero whose attack target is on the same side
//     deals 0; every other case is MissileWeapon's roll.
//   * proc() (:47-60): a charged shot against its own thrower does nothing;
//     a same-side defender gets Adrenaline for Adrenaline.DURATION and takes
//     no further on-hit effects; an enemy gets Cripple for
//     Cripple.DURATION/2. Then the normal super chain runs (a loud stub at
//     MissileWeapon::proc).
//
// ASSETS: `image = ItemSpriteSheet.ADRENALINE_DART` is an unported asset id;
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

class AdrenalineDart : public TippedDart {
public:
	AdrenalineDart();
	~AdrenalineDart() override = default;

	// Java (:37-45).
	int damageRoll(actors::Char* owner) override;

	// Java (:47-60).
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
