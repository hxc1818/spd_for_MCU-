// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// abilities.warrior.Endure (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/hero/
//   abilities/warrior/Endure.java (189 lines)
//
// WHAT THIS IS: the Warrior's Endure armor ability and its nested
// Endure$EndureTracker buff.
//
// STRUCTURE (Talent.h's precedent): the Java nested helper becomes a
// top-level C++ class named by its simple name -- EndureTracker -- while the
// save name stays Java's binary "...warrior.Endure$EndureTracker".
//
// PORTED IN FULL:
//   * Endure's constructor (baseChargeUse = 50), talents() and the Messages
//     identity seams;
//   * EndureTracker's fields (enduring, damageBonus, hitsLeft), its POSITIVE
//     type, the "enduring"/"damage_bonus"/"hits_left" save keys, icon(),
//     tintIcon(), iconFadePercent(), desc(), adjustDamageTaken(),
//     endEnduring()'s bookkeeping and damageFactor().
//
// LOUD STUBS / SKIPPED (each keeps Java's shape where it can):
//   * activate(): armor.charge/updateQuickslot (ClassArmor is unported). The
//     refusal is deferred to the end of the method so the ported hero-side
//     statements (the tracker prolong, the Combo query, Invisibility.dispel)
//     still run; the trailing hero.spendAndNext(3f) is therefore not reached.
//   * the Combo branch refuses when a Combo buff is attached (Combo is
//     unported; nothing in this build can attach it).
//   * EndureTracker::endEnduring()'s Speck/SpellSprite/Sample visuals are
//     skipped (sprite-only); the damage bookkeeping before them is real.
//   * hero.sprite.operate(...) is skipped: CharSprite is unported and the only
//     representable sprite state is null.
#pragma once

#include <cstdint>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/ArmorAbility.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {
namespace abilities {
namespace warrior {

// Java: public static class EndureTracker extends FlavourBuff
// (Endure.java:71-178).
class EndureTracker : public buffs::FlavourBuff {
public:
	// Java's instance initializer: { type = buffType.POSITIVE; } (:73-75).
	EndureTracker();

	// Java: public boolean enduring = true; (:77)
	bool enduring = true;
	// Java: public int damageBonus = 0; (:79)
	int32_t damageBonus = 0;
	// Java: public int hitsLeft = 0; (:80)
	int32_t hitsLeft = 0;

	// Java (:82-100).
	int32_t icon() override;
	void tintIcon(watabou::noosa::Image& icon) override;
	float iconFadePercent() override;
	spd::String desc() override;

	// Java (:102-115).
	float adjustDamageTaken(float damage);
	// Java (:117-143). The visuals at the end are skipped (see the header).
	void endEnduring();
	// Java (:145-157).
	float damageFactor(float damage);

	// Java (:159-177): ENDURING/DAMAGE_BONUS/HITS_LEFT.
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

// Java: public class Endure extends ArmorAbility (Endure.java:45).
class Endure : public ArmorAbility {
public:
	// Java's instance initializer: { baseChargeUse = 50f; } (:47-49).
	Endure();

	// Java (:186-188).
	std::vector<Talent> talents() override;

	const char* javaClassName() const override;
	const messages::MessageClass* messageClass() const override;

protected:
	// Java (:51-69). See the header note for the deferred armor refusal.
	void activate(items::armor::ClassArmor& armor, Hero& hero,
	              int32_t target) override;
};

}  // namespace warrior
}  // namespace abilities
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
