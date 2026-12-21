// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.armor.curses.AntiEntropy
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/armor/
//   curses/AntiEntropy.java (70 lines), an Armor.Glyph curse.
//
// PORTED:
//   * proc() (:41-59): the 1/8 chance gate, the NEIGHBOURS8 Freezing.affect
//     sweep, the water check and Burning.reignite(defender, 4).
//   * curse() (:66-69) -- true.
//
// GUARDED (Wave 69): the sprite burst (:54, FlameParticle) runs through the
// ported CharSprite::emitter()/Emitter when a sprite and a live scene exist,
// and is skipped otherwise (no scene pool). glowing() (:61-64) is served by
// Armor::Glyph::glowing()'s class-name table (Armor.cpp).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace armor {
namespace curses {

class AntiEntropy : public Armor::Glyph {
public:
	// Java: @Override public int proc(Armor, Char, Char, int) (:41-59).
	int proc(Armor& armor, actors::Char& attacker, actors::Char& defender,
	         int damage) override;

	// Java: @Override public boolean curse() (:66-69).
	bool curse() override;

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace curses
}  // namespace armor
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
