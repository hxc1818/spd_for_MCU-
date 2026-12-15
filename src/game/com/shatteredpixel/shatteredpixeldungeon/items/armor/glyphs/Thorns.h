// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Thorns
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/armor/
//   glyphs/Thorns.java (61 lines): the retaliatory-bleeding glyph.
//
//   * proc() (:33-51): the level-scaled chance (level+2)/(level+12) *
//     procChanceMultiplier(defender); when the attacker's alignment differs
//     from the defender's and the draw passes, Bleeding is applied to the
//     attacker with level round((4 + level) * max(1, chance)).
//
// NOT PORTED: the RED ItemSprite.Glowing (the C++ Glyph surface has no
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

class Thorns : public Armor::Glyph {
public:
	// Java (:33-51).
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
