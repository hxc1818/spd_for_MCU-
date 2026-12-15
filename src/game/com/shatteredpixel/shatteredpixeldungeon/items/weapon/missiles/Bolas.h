// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// missiles.Bolas (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   missiles/Bolas.java (58 lines)
//
// PORTED:
//   * the instance initialiser's data (:32-39): tier = 3, baseUses = 5 and
//     hitSoundPitch = 1f (sticky/bones keep MissileWeapon's defaults);
//   * min(int) (:41-45): 2*(tier-1) + 0*lvl;
//   * max(int) (:47-51): 3*tier + (tier-1)*lvl;
//   * proc()'s Cripple prolong (:53-57):
//     Buff.prolong(defender, Cripple.class, Cripple.DURATION/2).
//
// LOUD STUB: Bolas::proc's `super.proc(attacker, defender, damage)`.
// MissileWeapon::proc is itself a loud stub in this port (enchantment sharing,
// ShardOfOblivion, Talent and the ID-progress handoff), so after the Cripple
// prolong that call aborts; the prolong is the only reachable effect.
//
// ASSETS: Java's `image = ItemSpriteSheet.BOLAS` and
// `hitSound = Assets.Sounds.HIT` are unported asset constants. The image id
// stays 0 and the sound id stays empty (KindOfWeapon's Assets note);
// hitSoundPitch (1f) is real data and is kept. This is an asset-layer gap, not
// a gameplay one.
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

class Bolas : public MissileWeapon {
public:
	// Java (:32-39): the instance initialiser.
	Bolas();

	// Java (:41-45). The using-declaration restores MissileWeapon::min() next
	// to this min(int) (C++ hides base overloads by name).
	using MissileWeapon::min;
	int min(int32_t lvl) override;

	// Java (:47-51). Likewise for max().
	using MissileWeapon::max;
	int max(int32_t lvl) override;

	// Java (:53-57). The Cripple prolong is real; the super call is a loud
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
