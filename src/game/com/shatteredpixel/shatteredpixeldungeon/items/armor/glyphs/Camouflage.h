// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Camouflage
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/armor/
//   glyphs/Camouflage.java (62 lines): the tall-grass invisibility glyph.
//
//   * proc() (:36-40): returns damage unchanged -- the real effect triggers in
//     HighGrass.trample (unported, no caller yet).
//   * activate(ch, level) (:42-50): level -1 does nothing; otherwise
//     Invisibility is prolonged for round((3 + level/2f) * m) turns, where m
//     is genericProcChanceMultiplier (a loud stub in Armor.cpp for its
//     unported factors).
//
// NOT PORTED (visual/audio only, no headless state): the GREEN
// ItemSprite.Glowing and Sample.INSTANCE.play(Assets.Sounds.MELD). The
// heroFOV read itself is kept (with the level null-check Java's NPE implies).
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

class Camouflage : public Armor::Glyph {
public:
	// Java (:36-40).
	int proc(Armor& armor, actors::Char& attacker, actors::Char& defender,
	         int damage) override;

	// Java (:42-50).
	static void activate(actors::Char& ch, int level);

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
