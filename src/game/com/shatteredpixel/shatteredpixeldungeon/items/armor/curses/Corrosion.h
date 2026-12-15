// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.armor.curses.Corrosion
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/armor/
//   curses/Corrosion.java (63 lines), an Armor.Glyph curse.
//
// PORTED:
//   * proc() (:38-52): the 1/10 chance gate, the NEIGHBOURS9 walk, the
//     Actor.findChar lookup and Ooze.set(Ooze.DURATION/2).
//   * curse() (:59-62) -- true.
//
// GUARDED: Splash.at(pos+i, 0x000000, 5) (:45) is the effects.Splash particle
// burst, which is unported; it is skipped (purely visual, no game state).
// glowing() (:54-57) is ItemSprite.Glowing, which the C++ Glyph base does not
// declare.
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

class Corrosion : public Armor::Glyph {
public:
	// Java: @Override public int proc(Armor, Char, Char, int) (:38-52).
	int proc(Armor& armor, actors::Char& attacker, actors::Char& defender,
	         int damage) override;

	// Java: @Override public boolean curse() (:59-62).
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
