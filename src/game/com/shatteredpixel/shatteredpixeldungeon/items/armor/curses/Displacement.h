// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.armor.curses.Displacement
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/armor/
//   curses/Displacement.java (55 lines), an Armor.Glyph curse.
//
// PORTED:
//   * proc() (:34-44): the 1/20 chance gate, ScrollOfTeleportation.teleportChar
//     and the "damage becomes 0" return.
//   * curse() (:51-54) -- true.
//
// glowing() (:46-49) is ItemSprite.Glowing, which the C++ Glyph base does not
// declare (ItemSprite is unported).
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

class Displacement : public Armor::Glyph {
public:
	// Java: @Override public int proc(Armor, Char, Char, int) (:34-44).
	int proc(Armor& armor, actors::Char& attacker, actors::Char& defender,
	         int damage) override;

	// Java: @Override public boolean curse() (:51-54).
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
