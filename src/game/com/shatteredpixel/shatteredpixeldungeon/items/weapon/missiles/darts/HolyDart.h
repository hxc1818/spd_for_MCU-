// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// missiles.darts.HolyDart (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   missiles/darts/HolyDart.java (75 lines).
//
// PORTED:
//   * damageRoll() (:41-49): a hero whose attack target is on the same side
//     deals 0; every other case is MissileWeapon's roll;
//   * proc() (:51-74): a charged shot against the thrower does nothing extra;
//     same-side defenders get Bless for round(DURATION) and no further
//     on-hit effects; UNDEAD/DEMONIC defenders take
//     NormalIntRange(10 + depth/3, 20 + depth/3) bonus damage (the dart as
//     the damage source) and are NOT blessed; everyone else is blessed unless
//     a charged shot is being processed. Then the normal super chain runs (a
//     loud stub at MissileWeapon::proc).
//
// The shadow-particle burst and the BURNING sound are VFX/audio and are
// skipped while the headless sprite is null; a non-null sprite aborts.
//
// NOTE: Dungeon::scalingDepth() is a loud stub while a hero exists (the
// AscensionChallenge branch is unported) -- a property of the Dungeon port.
//
// ASSETS: `image = ItemSpriteSheet.HOLY_DART` is an unported asset id; image_
// keeps Item's default.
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

class HolyDart : public TippedDart {
public:
	HolyDart();
	~HolyDart() override = default;

	// Java (:41-49).
	int damageRoll(actors::Char* owner) override;

	// Java (:51-74).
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
