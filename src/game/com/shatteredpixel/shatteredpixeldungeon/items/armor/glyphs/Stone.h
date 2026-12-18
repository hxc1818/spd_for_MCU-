// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Stone
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/armor/
//   glyphs/Stone.java (118 lines): the glyph that trades evasion for damage
// reduction.
//
//   * proc() (:44-101): the accuracy/evasion snapshot with `testing` set (so
//     Char.attackSkill/defenseSkill can tell they are being measured), the
//     Buff-applied accuracy/evasion factors (Bless 1.25, Hex 0.8, Daze 0.5),
//     the hit-chance curve and the "75% of dodge chance is applied as damage
//     reduction" gate(0.25, (1+3*hit)/4, 1) are Java's.
//   * testing/testingEvasion() (:103-108): the flag Armor.evasionFactor()
//     reads.
//
// GUARDED (loud refusal when the Java condition is reachable):
//   * ChampionEnemy's per-buff evasionAndAccuracyFactor() -- attached
//     ChampionEnemy buffs;
//   * AscensionChallenge.statModifier() -- attached AscensionChallenge;
//   * the hero's BLESS talent factor (:66-72) -- Dungeon.hero is dereferenced
//     unconditionally in Java, and the factor itself is ported once the hero
//     exists (hasTalent/pointsInTalent are).
// TAKEN AS JAVA'S NO-EFFECT VALUE: FerretTuft.evasionMultiplier() (no trinket
// system is ported, so no FerretTuft can be equipped: 1).
//
// The final `evasion *= genericProcChanceMultiplier(defender)` is the ported
// Armor::Glyph::genericProcChanceMultiplier (RingOfArcana, AuraOfProtection,
// LifeLink, the Aura of Protection talent).
//
// NOT PORTED: the GREY ItemSprite.Glowing (the C++ Glyph surface has no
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

class Stone : public Armor::Glyph {
public:
	// Java (:44-101).
	int proc(Armor& armor, actors::Char& attacker, actors::Char& defender,
	         int damage) override;

	// Java (:103-108): Armor.evasionFactor() asks this while it measures the
	// owner's evasion.
	static bool testingEvasion();

	const char* javaClassName() const override;
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

private:
	// Java: private static boolean testing = false; (:103)
	static bool testing;
};

}  // namespace glyphs
}  // namespace armor
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
