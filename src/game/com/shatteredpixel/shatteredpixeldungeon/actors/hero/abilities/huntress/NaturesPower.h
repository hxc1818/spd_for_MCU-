// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// abilities.huntress.NaturesPower (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/hero/
//   abilities/huntress/NaturesPower.java (80 lines).
//
// WHAT THIS IS: the Huntress armor ability that prolongs the
// NaturesPower$naturesPowerTracker buff (8 turns, two extensions).
//
// STRUCTURE: the Java nested helper NaturesPower$naturesPowerTracker is a
// TOP-LEVEL C++ class in this namespace, named by its Java simple name --
// the Talent.h precedent for Java Outer$Inner helpers. Every
// javaClassName()/messageClass() string keeps the exact '$' JVM binary
// name.
//
// PORTED IN FULL (headless):
//   * naturesPowerTracker: DURATION (8f), extensionsLeft (2), extend(int)'s
//     guard + spend + decrement, and iconFadePercent()'s clamp math;
//   * NaturesPower::talents() and messageClass().
//
// LOUD, DOCUMENTED STUBS:
//   * NaturesPower::activate() -- the hero-side Buff.prolong and the
//     extensionsLeft reset are real; the sprite/Sample/LeafParticle lines
//     are rendering only and skipped (the Awareness precedent), then the
//     armor.charge/updateQuickslot lines refuse because ClassArmor is
//     unported. Invisibility.dispel() and hero.spendAndNext() come after
//     them in Java and are unreachable in this build (documented in the
//     .cpp).
//   * naturesPowerTracker::icon() -- BuffIndicator.NATURE_POWER has no
//     ported constant, and BuffIndicator.h is outside this batch's owned
//     files.
//   * NaturesPower::icon() is NOT declared: Java returns the unported
//     HeroIcon.NATURES_POWER constant, so the inherited ArmorAbility::icon()
//     loud stub is the port's answer (ArmorAbility.h's own policy).
#pragma once

#include <cstdint>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/ArmorAbility.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {
namespace abilities {
namespace huntress {

// Java: public static class naturesPowerTracker extends FlavourBuff
// (NaturesPower.java:70-97) -- a POSITIVE FlavourBuff.
class naturesPowerTracker : public buffs::FlavourBuff {
public:
	// Java: public static final float DURATION = 8f; (:76).
	static constexpr float DURATION = 8.0f;

	// Java: public int extensionsLeft = 2; (:78) -- NOT a save field (the
	// Java class has no store/restore, so it resets with a fresh instance).
	int32_t extensionsLeft = 2;

	// Java's instance initializer (:72-74): type = buffType.POSITIVE.
	naturesPowerTracker();

	// Java (:80-85): spend the turns and use one extension, only while an
	// extension is left and the request is positive.
	void extend(int32_t turns);

	// Java (:87-90) -- LOUD STUB, see the header note.
	int32_t icon() override;

	// Java (:92-95): max(0, (DURATION - visualcooldown())/DURATION).
	float iconFadePercent() override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

// Java: public class NaturesPower extends ArmorAbility (NaturesPower.java:38).
class NaturesPower : public ArmorAbility {
public:
	// Java's instance initializer (:40-42): baseChargeUse = 35f.
	NaturesPower();

	// Java (:45-58). PARTIAL, see the header note.
	void activate(items::armor::ClassArmor& armor, Hero& hero,
	              int32_t target) override;

	// Java (:66-68).
	std::vector<Talent> talents() override;

	const char* javaClassName() const override;
	const messages::MessageClass* messageClass() const override;
};

}  // namespace huntress
}  // namespace abilities
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
