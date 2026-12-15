// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// abilities.cleric.AscendedForm (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/hero/
//   abilities/cleric/AscendedForm.java (166 lines).
//
// WHAT THIS IS: the Cleric armor ability that grants the AscendBuff shield
// (30 shielding, 10 turns, never detaching at zero) and resets its counters.
//
// STRUCTURE: the Java nested helper AscendedForm$AscendBuff is a TOP-LEVEL
// C++ class in this namespace, named by its Java simple name -- the Talent.h
// precedent for Java Outer$Inner helpers. Every javaClassName()/
// messageClass() string keeps the exact '$' JVM binary name.
//
// PORTED IN FULL (headless):
//   * AscendBuff: the initializer (POSITIVE, detachesAtZero = false,
//     shieldUsePriority = 1), DURATION, the left/spellCasts/flashCasts/
//     divineInverventionCast fields, reset()/extend(), act() (the turn timer
//     and the DivineShield sweep), iconFadePercent(), iconTextDisplay(),
//     desc() and the four save keys;
//   * AscendedForm: baseChargeUse = 50, talents() and messageClass().
//
// LOUD, DOCUMENTED STUBS:
//   * AscendedForm::activate() -- the hero-side Buff.affect + reset() are
//     real; hero.sprite.operate/Sample/Flare are rendering/audio only and
//     skipped (the Awareness precedent); the armor.charge/updateQuickslot
//     lines refuse because ClassArmor is unported. Invisibility.dispel() and
//     hero.spendAndNext() come after them in Java and are unreachable here
//     (documented in the .cpp).
//   * AscendBuff::icon() -- BuffIndicator.ASCEND has no ported constant, and
//     BuffIndicator.h is outside this batch's owned files.
//   * AscendBuff::fx() -- CharSprite is unported; the headless null sprite is
//     a no-op and a real one refuses loudly (the Invisibility::fx policy).
//   * AscendedForm::icon() is NOT declared: Java returns the unported
//     HeroIcon.ASCENDED_FORM constant, so the inherited ArmorAbility::icon()
//     loud stub is the port's answer (ArmorAbility.h's own policy).
#pragma once

#include <cstdint>
#include <vector>

#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/ShieldBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/ArmorAbility.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {
namespace abilities {
namespace cleric {

// Java: public static class AscendBuff extends ShieldBuff
// (AscendedForm.java:74-164).
class AscendBuff : public buffs::ShieldBuff {
public:
	// Java: public static float DURATION = 10f; (:83) -- NOT final, so not
	// constexpr; defined in the .cpp.
	static float DURATION;

	// Java's instance initializer (:76-81): POSITIVE, detachesAtZero = false,
	// shieldUsePriority = 1.
	AscendBuff();

	// Java (:106-109).
	int32_t left = 10;
	int32_t spellCasts = 0;
	int32_t flashCasts = 0;
	bool divineInverventionCast = false;

	// Java: public void reset() (:111-114): setShield(30) and left = (int)
	// DURATION.
	void reset();

	// Java: public void extend( int amt ) (:116-118).
	void extend(int32_t amt);

	// Java: @Override public boolean act() (:120-135).
	bool act() override;

	// Java: @Override public int icon() (:85-88) -- LOUD STUB, see the header.
	int32_t icon() override;

	// Java: @Override public float iconFadePercent() (:90-93).
	float iconFadePercent() override;

	// Java: @Override public String iconTextDisplay() (:95-98).
	spd::String iconTextDisplay() override;

	// Java: @Override public void fx(boolean on) (:100-104) -- CharSprite.
	void fx(bool on) override;

	// Java: @Override public String desc() (:137-140).
	spd::String desc() override;

	// Java (:147-163): "left", "spell_casts", "flash_casts",
	// "divine_intervention_cast".
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

// Java: public class AscendedForm extends ArmorAbility
// (AscendedForm.java:43).
class AscendedForm : public ArmorAbility {
public:
	// Java's instance initializer (:45-47): baseChargeUse = 50f.
	AscendedForm();

	// Java (:49-62). PARTIAL, see the header note. `target` is Java's
	// Integer target; -1 is the port's sentinel for Java's null.
	void activate(items::armor::ClassArmor& armor, Hero& hero,
	              int32_t target) override;

	// Java (:69-72), declaration order.
	std::vector<Talent> talents() override;

	const char* javaClassName() const override;
	const messages::MessageClass* messageClass() const override;
};

}  // namespace cleric
}  // namespace abilities
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
