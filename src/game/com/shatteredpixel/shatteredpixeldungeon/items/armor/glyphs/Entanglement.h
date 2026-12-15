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
//     round((5 + 2*level) * max(1, chance)) are computed exactly;
//
// GUARDED: Earthroot.Armor (the buff the proc applies) is not ported -- the
// registry only holds an unportedClass() stub for
// com.shatteredpixel.shatteredpixeldungeon.plants.Earthroot$Armor -- so a
// proc that fires refuses loudly at that Java call site, naming the class.
// The CellEmitter particle burst and PixelScene.shake are visual-only and are
// documented there too.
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
