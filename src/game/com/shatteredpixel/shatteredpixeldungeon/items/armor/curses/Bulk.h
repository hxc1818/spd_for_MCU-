// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.armor.curses.Bulk
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/armor/
//   curses/Bulk.java (63 lines), an Armor.Glyph curse.
//
// PORTED:
//   * proc() (:36-39) -- no proc effect; Char.speed() is where the curse acts.
//   * speedBoost(owner, level) (:42-52) -- the -1 / non-door passthrough and
//     the 1/3 multiplier on a door cell. The multiplier calls Java's
//     genericProcChanceMultiplier; with none of its content ported that value
//     is exactly 1.0f (see GlyphCurseSupport.h).
//   * curse() (:59-62) -- true.
//
// GUARDED: the ShadowParticle emitter start (:47-49) only runs when a
// CharSprite exists; none does in this build. glowing() (:54-57) is
// ItemSprite.Glowing, which the C++ Glyph base does not declare.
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

class Bulk : public Armor::Glyph {
public:
	// Java: @Override public int proc(Armor, Char, Char, int) (:36-39).
	int proc(Armor& armor, actors::Char& attacker, actors::Char& defender,
	         int damage) override;

	// Java: public static float speedBoost(Char owner, int level) (:42-52).
	static float speedBoost(actors::Char& owner, int level);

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
