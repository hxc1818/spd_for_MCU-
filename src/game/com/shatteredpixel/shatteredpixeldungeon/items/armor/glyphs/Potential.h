// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Potential
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/armor/
//   glyphs/Potential.java (58 lines): the wand-recharging glyph.
//
//   * proc() (:42-57): the level-scaled chance (level+1)/(level+6) *
//     procChanceMultiplier(defender), the Random.Float() draw and the
//     `defender instanceof Hero` gate are Java's. powerMulti =
//     max(1, chance).
//
// GUARDED: Hero.belongings.charge(powerMulti) is not ported
// (Belongings.h has no charge()), so a proc that fires on a Hero refuses
// loudly at that call site; the EnergyParticle burst is visual-only.
//
// NOT PORTED: the WHITE ItemSprite.Glowing (the C++ Glyph surface has no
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

class Potential : public Armor::Glyph {
public:
	// Java (:42-57).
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
