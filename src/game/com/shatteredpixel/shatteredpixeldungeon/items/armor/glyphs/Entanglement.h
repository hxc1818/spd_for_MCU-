// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Entanglement
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/armor/
//   glyphs/Entanglement.java (73 lines): the earthen-armor glyph.
//
//   * proc() (:42-61): the level-scaled chance (a flat 1/4 *
//     procChanceMultiplier) and the shield level formula
//     round((5 + 2*level) * max(1, chance)) are computed exactly, then
//     Earthroot.Armor is attached and the leaf burst runs (the emitter is
//     null headless, so the burst is skipped there).
//
// NOT PORTED: the BROWN ItemSprite.Glowing (the C++ Glyph surface has no
// glowing()).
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

class Entanglement : public Armor::Glyph {
public:
	// Java (:42-61).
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
