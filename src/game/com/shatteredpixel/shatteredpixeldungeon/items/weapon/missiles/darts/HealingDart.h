// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// missiles.darts.HealingDart (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   missiles/darts/HealingDart.java (68 lines).
//
// PORTED:
//   * the instance initialiser's real data (:33-36): usesTargeting = false
//     ("you never want to throw this at an enemy"); image is an unported
//     asset id;
//   * damageRoll() (:38-46): a hero whose attack target is on the same side
//     deals 0; every other case is MissileWeapon's roll;
//   * proc() (:48-66): during a charged shot against the thrower or an enemy,
//     the super chain runs unchanged. Otherwise PotionOfHealing.cure() and a
//     Healing buff of (int)(0.5*HT + 30), 0.25f per tick, 0 flat are applied;
//     a same-side defender takes no further on-hit effects, everyone else
//     continues to the super chain (a loud stub at MissileWeapon::proc).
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

class HealingDart : public TippedDart {
public:
	// Java (:33-36): the instance initialiser.
	HealingDart();
	~HealingDart() override = default;

	// Java (:38-46).
	int damageRoll(actors::Char* owner) override;

	// Java (:48-66).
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
