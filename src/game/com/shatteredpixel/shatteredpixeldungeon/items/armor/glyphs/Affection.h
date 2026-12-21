// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Affection
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/armor/
//   glyphs/Affection.java (68 lines): a rare armor glyph that charms the
// attacker.
//
//   * proc() (:42-63): the level-scaled chance
//     (level+2)/(level+10) * procChanceMultiplier(defender); on a proc it
//     applies Charm for Charm.DURATION * max(1, chance) turns and points the
//     charm at the defender (Charm.object = defender.id()).
//
// VISUAL (ported in Wave 69): the Speck.HEART burst runs through the ported
// CharSprite::centerEmitter()/Emitter when a sprite and a live scene exist, and
// is skipped otherwise (no scene pool). The PINK ItemSprite.Glowing is served
// by Armor::Glyph::glowing()'s class-name table (Armor.cpp).
//
// The proc-chance multiplier itself is Armor::Glyph::genericProcChanceMultiplier
// in Armor.cpp (RingOfArcana, AuraOfProtection, LifeLink and the Aura of
// Protection talent); the arithmetic up to it is Java's.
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

class Affection : public Armor::Glyph {
public:
	// Java (:42-63).
	int proc(Armor& armor, actors::Char& attacker, actors::Char& defender,
	         int damage) override;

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
