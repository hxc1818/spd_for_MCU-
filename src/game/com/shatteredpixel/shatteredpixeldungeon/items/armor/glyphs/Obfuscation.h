// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Obfuscation
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/armor/
//   glyphs/Obfuscation.java (50 lines): the stealth glyph.
//
//   * proc() (:32-36): returns damage unchanged -- the real effect triggers in
//     Char.stealth(), which calls stealthBoost (Char.cpp documents the
//     omission of the glyph factor while glyphLevel needs the hero's armor).
//   * stealthBoost(owner, level) (:38-43): 0 at level -1 (the no-glyph
//     contract), otherwise (1 + level/3f) * m, with m =
//     genericProcChanceMultiplier -- a loud stub in Armor.cpp for its
//     unported factors.
//
// NOT PORTED: the GREY ItemSprite.Glowing (the C++ Glyph surface has no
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

class Obfuscation : public Armor::Glyph {
public:
	// Java (:32-36).
	int proc(Armor& armor, actors::Char& attacker, actors::Char& defender,
	         int damage) override;

	// Java (:38-43).
	static float stealthBoost(actors::Char& owner, int level);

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
