// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Flow
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/armor/
//   glyphs/Flow.java (77 lines): the water-speed glyph.
//
//   * proc() (:38-42): returns damage unchanged -- the real effect triggers in
//     Char.speed(), which calls speedBoost (Char.cpp documents the omission of
//     the glyph factors while glyphLevel needs the hero's armor).
//   * speedBoost(owner, level) (:44-63): level -1 is 1 (the no-glyph
//     contract); otherwise the duration (level+2)/4f * m is computed, on water
//     FlowTracker is prolonged by duration-0.5f when that is worth it, and the
//     boost is 2f while on water or while a FlowTracker is attached, else 1f.
//     m is genericProcChanceMultiplier -- a loud stub in Armor.cpp for its
//     unported factors (RingOfArcana, AuraOfProtection, LifeLink, talent).
//   * FlowTracker (:70): an empty FlavourBuff.
//
// NOT PORTED (visual only): the BLUE ItemSprite.Glowing and the Speck.BLUE_LIGHT
// emitter; with a non-null sprite the boost refuses loudly instead.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace armor {
namespace glyphs {

class Flow : public Armor::Glyph {
public:
	// Java (:38-42).
	int proc(Armor& armor, actors::Char& attacker, actors::Char& defender,
	         int damage) override;

	// Java (:44-63).
	static float speedBoost(actors::Char& owner, int level);

	// Java: public static class FlowTracker extends FlavourBuff {}
	// (:70): no members of its own; act() is FlavourBuff's expiry.
	class FlowTracker : public actors::buffs::FlavourBuff {
	public:
		const char* javaClassName() const override;
		bool isInstanceOf(const char* javaClassName) const override;
		const messages::MessageClass* messageClass() const override;
	};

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
