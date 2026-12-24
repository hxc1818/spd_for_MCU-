// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// missiles.darts.CleansingDart (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   missiles/darts/CleansingDart.java (90 lines).
//
// PORTED:
//   * damageRoll() (:41-49): a hero whose attack target is on the same side
//     deals 0; every other case is MissileWeapon's roll;
//   * proc() (:51-89): a charged shot against the thrower does nothing extra;
//     same-side defenders are cleansed (LOUD STUB: PotionOfCleansing is
//     unported); enemy defenders lose every POSITIVE buff that is not
//     ChampionEnemy or Crossbow$ChargedShot (both unported, so both
//     isInstanceOf tests are false until they land). If the cleansed buffs
//     were keeping the defender alive, Java kills it and continues. The Mob
//     re-wander branch aborts: `defender instanceof Mob` has no -fno-rtti
//     seam on Char. Finally the normal super chain runs (a loud stub at
//     MissileWeapon::proc).
//
// ASSETS: `image = ItemSpriteSheet.CLEANSING_DART` is an unported asset id;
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

class CleansingDart : public TippedDart {
public:
	CleansingDart();
	~CleansingDart() override = default;

	// Java (:41-49).
	int damageRoll(actors::Char* owner) override;

	// Java (:51-89).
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
