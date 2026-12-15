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
// NOT PORTED (visual only, no headless state): the PINK
// ItemSprite.Glowing (glowing() is not part of the C++ Glyph surface at all)
// and the Speck.HEART burst -- with a real sprite attached the proc refuses
// loudly instead of pretending the particles played.
//
// The proc-chance multiplier itself is Armor::Glyph::genericProcChanceMultiplier
// in Armor.cpp, a loud stub for its unported factors (RingOfArcana,
// AuraOfProtection, LifeLink and the talent); the arithmetic up to it is
// Java's.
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
