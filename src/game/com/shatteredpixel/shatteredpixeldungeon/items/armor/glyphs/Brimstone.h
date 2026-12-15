// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Brimstone
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/armor/
//   glyphs/Brimstone.java (45 lines): the fire-proof armor glyph.
//
//   * proc() (:32-36): returns damage unchanged -- the real effect triggers in
//     Char.isImmune() (Burning immunity) and in Burning.reignite() (the
//     per-turn barrier), both of which ask the char's glyphLevel for this
//     class. Char.cpp's isImmune() already carries the Burning clause.
//
// NOT PORTED: the ORANGE ItemSprite.Glowing (the sprite layer is not part of
// the C++ Glyph surface).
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

class Brimstone : public Armor::Glyph {
public:
	// Java (:32-36).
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
