// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Swiftness
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/armor/
//   glyphs/Swiftness.java (78 lines): the out-of-combat speed glyph.
//
//   * proc() (:38-42): returns damage unchanged -- the real effect triggers in
//     Char.speed(), which calls speedBoost (Char.cpp documents the omission of
//     the glyph factors while glyphLevel needs the hero's armor).
//   * speedBoost(owner, level) (:44-71): level -1 is 1; a passable path of at
//     most 3 tiles to any ENEMY char means 1 (no boost), otherwise
//     (1.2 + 0.04*level) * m. The distance map is the ported
//     PathFinder.buildDistanceMap over Dungeon.level.passable; m is the
//     ported genericProcChanceMultiplier.
//
// VISUAL (ported in Wave 69): the Speck.YELLOW_LIGHT emitter runs through the
// ported CharSprite::emitter()/Emitter for a visible sprite in a live scene
// (its particle count is the same Random draw as Java); the YELLOW
// ItemSprite.Glowing is served by Armor::Glyph::glowing()'s table.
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

class Swiftness : public Armor::Glyph {
public:
	// Java (:38-42).
	int proc(Armor& armor, actors::Char& attacker, actors::Char& defender,
	         int damage) override;

	// Java (:44-71).
	static float speedBoost(actors::Char& owner, int level);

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
