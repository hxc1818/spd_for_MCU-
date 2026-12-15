// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// missiles.FishingSpear (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   missiles/FishingSpear.java (46 lines)
//
// PORTED:
//   * the instance initialiser's data (:31-37): tier = 2 and
//     hitSoundPitch = 1.1f (sticky/bones/baseUses keep MissileWeapon's
//     defaults);
//   * proc()'s Piranha branch (:39-45): when the defender is a Piranha,
//     damage = Math.max(damage, defender.HP/2) (integer division).
//
// LOUD STUB: proc()'s `return super.proc(attacker, defender, damage)`.
// MissileWeapon::proc is itself a loud stub in this port (enchantment sharing,
// ShardOfOblivion, Talent and the ID-progress handoff), so every throw aborts
// there; the Piranha damage adjustment above is the only reachable effect.
//
// ASSETS: Java's `image = ItemSpriteSheet.FISHING_SPEAR` and
// `hitSound = Assets.Sounds.HIT_STAB` are unported asset constants. The image
// id stays 0 and the sound id stays empty (KindOfWeapon's Assets note);
// hitSoundPitch (1.1f) is real data and is kept. This is an asset-layer gap,
// not a gameplay one.
//
// The class is registered with the save registry under its JVM binary name.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/MissileWeapon.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace weapon {
namespace missiles {

class FishingSpear : public MissileWeapon {
public:
	// Java (:31-37): the instance initialiser.
	FishingSpear();

	// Java (:39-45). The Piranha branch is real; the super call is a loud
	// stub (see the header note).
	int proc(actors::Char* attacker, actors::Char* defender,
	         int damage) override;

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace missiles
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
