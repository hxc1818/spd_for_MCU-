// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.armor.curses.Overgrowth
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/armor/
//   curses/Overgrowth.java (73 lines), an Armor.Glyph curse.
//
// PORTED:
//   * proc() (:39-62): the 1/20 chance gate, the random SEED, couch() and
//     activate(), including the Warden subclass suspension around it.
//   * curse() (:69-72) -- true.
//
// GUARDED: CellEmitter/LeafParticle (:57) is unported rendering and is
// skipped. glowing() (:64-67) is ItemSprite.Glowing, which the C++ Glyph base
// does not declare.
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

class Overgrowth : public Armor::Glyph {
public:
	// Java: @Override public int proc(Armor, Char, Char, int) (:39-62).
	int proc(Armor& armor, actors::Char& attacker, actors::Char& defender,
	         int damage) override;

	// Java: @Override public boolean curse() (:69-72).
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
