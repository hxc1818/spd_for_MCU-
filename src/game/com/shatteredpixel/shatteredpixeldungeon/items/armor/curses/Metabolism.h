// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.armor.curses.Metabolism
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/armor/
//   curses/Metabolism.java (76 lines), an Armor.Glyph curse.
//
// PORTED:
//   * proc() (:40-65): the 1/6 chance gate and the Hero-only second gate.
//   * curse() (:72-75) -- true.
//
// GUARDED: the Hero branch needs the Hunger buff, which is NOT ported in this
// worktree (Wave 28A owns the buff content family). It is looked up by its
// dotted class name; if the class is absent the branch refuses loudly instead
// of healing without the satiety cost. The FloatingText/CharSprite status
// icon (:58) is unported UI and is skipped.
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
