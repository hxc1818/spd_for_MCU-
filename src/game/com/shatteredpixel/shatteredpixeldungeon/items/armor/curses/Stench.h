// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.armor.curses.Stench
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/armor/
//   curses/Stench.java (58 lines), an Armor.Glyph curse.
//
// PORTED:
//   * proc() (:36-47): the 1/8 chance gate and
//     GameScene.add( Blob.seed(defender.pos, 250, ToxicGas.class) ), whose
//     real half is Blob.seed plus Actor.add (the blob sprite is rendering).
//   * curse() (:54-57) -- true.
//
// glowing() (:49-52) is ItemSprite.Glowing, which the C++ Glyph base does not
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

class Stench : public Armor::Glyph {
public:
	// Java: @Override public int proc(Armor, Char, Char, int) (:36-47).
	int proc(Armor& armor, actors::Char& attacker, actors::Char& defender,
	         int damage) override;

	// Java: @Override public boolean curse() (:54-57).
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
