// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.armor.curses.Metabolism
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/armor/
//   curses/Metabolism.java (76 lines), an Armor.Glyph curse.
//
// PORTED:
//   * proc() (:40-65): the 1/6 chance gate, the Hero-only second gate, the
//     capped healing, the Hunger buff's satiety cost and the HP gain.
//   * curse() (:72-75) -- true.
//
// GUARDED: the FloatingText/CharSprite status icon (:58) needs a linked
// sprite; a headless char has none, so it is skipped exactly like Java's
// sprite would be absent in a headless world.
//
// glowing() (:67-70) is ItemSprite.Glowing, which the C++ Glyph base does not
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

class Metabolism : public Armor::Glyph {
public:
	// Java: @Override public int proc(Armor, Char, Char, int) (:40-65).
	int proc(Armor& armor, actors::Char& attacker, actors::Char& defender,
	         int damage) override;

	// Java: @Override public boolean curse() (:72-75).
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
