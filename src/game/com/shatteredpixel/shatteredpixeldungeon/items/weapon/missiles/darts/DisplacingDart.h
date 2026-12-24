// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// missiles.darts.DisplacingDart (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   missiles/darts/DisplacingDart.java (110 lines).
//
// PORTED: proc() (:43-109) -- a charged shot against a same-side defender is
// a no-op; otherwise a non-IMMOVABLE defender is teleported to a free,
// passable cell 8-10 steps from the attacker, preferring the closest visible
// candidate (heroFOV) and falling back to the closest non-visible one. The
// distance flood, the LARGE/openSpace check, Actor.findChar, appear() and
// occupyCell are all ported.
//
// WHAT IS A LOUD STUB:
//   * when the defender is the hero, Dungeon.observe() runs (a loud stub with
//     a test seam in this build) and GameScene.updateFog() is rendering only,
//     so it is skipped;
//   * when the chosen cell is outside the hero's FOV, Java appends a
//     TalismanOfForesight.CharAwareness buff -- TalismanOfForesight is not
//     ported, so that branch aborts by name.
//
// ASSETS: `image = ItemSpriteSheet.DISPLACING_DART` is an unported asset id;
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

class DisplacingDart : public TippedDart {
public:
	DisplacingDart();
	~DisplacingDart() override = default;

	// Java (:43-109).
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
