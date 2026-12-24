// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// missiles.darts.ShockingDart (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   missiles/darts/ShockingDart.java (62 lines).
//
// PORTED: proc() (:43-61) -- shock the defender for
// NormalIntRange(5 + depth/4, 10 + depth/4) with Electricity as the damage
// source, except while a charged shot is processed against a same-side
// defender; then the normal super chain runs.
//
// The damage-source token is Char::DamageSource: Java passes `new
// Electricity()`, and the port's token only carries a class name for non-Char,
// non-Buff sources, so it is Electricity's JVM binary name.
//
// The lightning arc is pure VFX (CharSprite/Lightning/Sample) and is skipped
// while the headless sprite is null; a non-null sprite aborts.
//
// NOTE: Dungeon::scalingDepth() is a loud stub while a hero exists (the
// AscensionChallenge branch is unported) -- a property of the Dungeon port.
// The super chain ends in MissileWeapon::proc(), a loud stub in this tree.
//
// ASSETS: `image = ItemSpriteSheet.SHOCKING_DART` is an unported asset id;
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

class ShockingDart : public TippedDart {
public:
	ShockingDart();
	~ShockingDart() override = default;

	// Java (:43-61).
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
