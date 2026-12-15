// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Repulsion
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/armor/
//   glyphs/Repulsion.java (63 lines): the knockback glyph.
//
//   * proc() (:36-61): the level-scaled chance (level+1)/(level+5) *
//     procChanceMultiplier(defender); when the attacker is adjacent and the
//     draw passes, the attacker is thrown away from the defender through
//     WandOfBlastWave.throwChar with power round(2 * max(1, chance)) and a
//     Ballistica trajectory of MAGIC_BOLT (the ported wand code owns the
//     actual throw).
//
// NOT PORTED: the WHITE ItemSprite.Glowing (the C++ Glyph surface has no
// glowing()).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace armor {
namespace glyphs {

class Repulsion : public Armor::Glyph {
public:
	// Java (:36-61).
	int proc(Armor& armor, actors::Char& attacker, actors::Char& defender,
	         int damage) override;

	const char* javaClassName() const override;
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace glyphs
}  // namespace armor
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
