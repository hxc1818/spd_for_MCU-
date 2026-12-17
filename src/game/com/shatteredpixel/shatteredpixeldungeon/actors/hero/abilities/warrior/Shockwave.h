// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// abilities.warrior.Shockwave (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/hero/
//   abilities/warrior/Shockwave.java (163 lines)
//
// WHAT THIS IS: the Warrior's Shockwave armor ability.
//
// PORTED IN FULL:
//   * the constructor (baseChargeUse = 35), targetingPrompt(), targetedPos()
//     and talents();
//   * activate(): the target guards, hero.busy(), the armor charge,
//     Item.updateQuickslot(), the Ballistica aim, the distance cap, the
//     ConeAOE construction, the PixelScene shake, and the per-enemy damage
//     roll (Hero::heroDamageIntRange, Shock Force scaling, drRoll, the
//     Striking Wave tracker/attackProc branch with Combo, and the
//     Paralysis/Cripple rider), then Invisibility.dispel and spendAndNext.
//
// SKIPPED:
//   * the MagicMissile rays/zap and the Sample audio are effects/audio only;
//     the MagicMissile callback body runs inline.
//   * the GLog self-target message is unported text only; the early return is
//     kept.
#pragma once

#include <cstdint>
#include <vector>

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

// Java: public class Shockwave extends ArmorAbility (Shockwave.java:50).
class Shockwave : public ArmorAbility {
public:
	// Java's instance initializer: { baseChargeUse = 35f; } (:52-54).
	Shockwave();

	// Java (:56-59).
	spd::String targetingPrompt() override;

	// Java (:61-64). NOT an override: the frozen ArmorAbility.h declares
	// targetedPos() non-virtual, so this is a C++ shadow (the
	// MagesStaff::buffedVisiblyUpgraded situation) -- a call through
	// ArmorAbility& still binds the base's loud stub.
	int32_t targetedPos(Char& user, int32_t dst);

	// Java (:159-162).
	// Java (:155): HeroIcon::SHOCKWAVE.
	int32_t icon() override;

	std::vector<Talent> talents() override;

	const char* javaClassName() const override;
	const messages::MessageClass* messageClass() const override;

protected:
	// Java (:66-152). See the header note.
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
