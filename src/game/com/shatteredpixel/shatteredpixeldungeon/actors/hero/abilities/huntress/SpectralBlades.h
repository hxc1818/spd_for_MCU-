// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// abilities.huntress.SpectralBlades (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/hero/
//   abilities/huntress/SpectralBlades.java (144 lines).
//
// WHAT THIS IS: the Huntress armor ability that throws spectral blades at a
// target and (with Fan of Blades) every enemy inside a cone, then attacks
// each one. The target selection is fully portable in this build:
// Ballistica, ConeAOE, Actor::findChar, Level's flag arrays, trueDistance
// and Hero's talent reads are all ported.
//
// PORTED IN FULL (headless):
//   * targetingPrompt() -- Messages.get(this, "prompt"); the class has no own
//     prompt, so the ArmorAbility superclass chain supplies it, exactly like
//     Java's getClass() walk;
//   * the target scan: findChar()'s path walk with wall penetration, the
//     field-of-view gate, the Fan of Blades cone, and the furthest-target
//     trimming loop;
//   * talents().
//
// LOUD, DOCUMENTED STUBS:
//   * activate() stops at `armor.charge -= chargeUse(hero)` (ClassArmor is
//     unported). The Shuriken prototype, MissileSprite callbacks and the
//     hero.attack()/Invisibility/spendAndNext tail that Java runs from those
//     callbacks are therefore unported (documented in the .cpp).
//   * icon() is NOT declared: Java returns HeroIcon.SPECTRAL_BLADES, and
//     HeroIcon is unported, so the inherited ArmorAbility::icon() loud stub
//     is the port's answer.
//   * the GLog.w() validation messages are skipped (GLog is unported); the
//     branches keep Java's control flow (Mageroyal precedent).
#pragma once

#include <cstdint>
#include <vector>

#include "compat/java_map.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/ArmorAbility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {
namespace abilities {
namespace huntress {

// Java: public class SpectralBlades extends ArmorAbility
// (SpectralBlades.java:45).
class SpectralBlades : public ArmorAbility {
public:
	// Java's instance initializer (:47-49): baseChargeUse = 25f.
	SpectralBlades();

	// Java (:51-54).
	spd::String targetingPrompt() override;

	// Java (:56-136). PARTIAL, see the header note.
	void activate(items::armor::ClassArmor& armor, Hero& hero,
	              int32_t target) override;

	// Java (:163-166).
	std::vector<Talent> talents() override;

	const char* javaClassName() const override;
	const messages::MessageClass* messageClass() const override;

private:
	// Java (:138-156): the first non-ally char on the ray, spending one
	// wall-penetration step per solid cell.
	Char* findChar(mechanics::Ballistica& path, Hero& hero,
	               int32_t wallPenetration,
	               spd::HashSet<Char*>& existingTargets);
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
