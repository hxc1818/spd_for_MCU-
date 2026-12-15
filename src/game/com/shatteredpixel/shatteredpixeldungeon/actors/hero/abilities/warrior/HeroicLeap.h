// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// abilities.warrior.HeroicLeap (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/hero/
//   abilities/warrior/HeroicLeap.java (147 lines)
//
// WHAT THIS IS: the Warrior's Heroic Leap armor ability and its nested
// HeroicLeap$DoubleJumpTracker buff.
//
// STRUCTURE (Talent.h's precedent): DoubleJumpTracker is a top-level C++
// class named by its Java simple name; its save name stays
// "...warrior.HeroicLeap$DoubleJumpTracker".
//
// PORTED IN FULL:
//   * the constructor (baseChargeUse = 35), targetingPrompt(), chargeUse()
//     (the Double Jump discount), talents() and the Messages identity seams;
//   * activate()'s rooted guard, the Ballistica route and the occupied-cell
//     back-trace;
//   * the jump callback body, INLINED (the sprite jump is an animation; the
//     port has no sprite -- the same inline treatment WandOfBlastWave gives
//     Pushing): hero.move(dest), occupyCell, the neighbour damage/push loop
//     (Body Slam's heroDamageIntRange is the only refusal there),
//     Invisibility.dispel, spendAndNext and the double-jump tracker swap.
//
// LOUD STUBS / SKIPPED:
//   * armor.charge/updateQuickslot -- ClassArmor is unported; the refusal is
//     deferred to the end of activate() so the representable hero-side code
//     still runs (see the .cpp).
//   * Dungeon.observe() -- a loud stub in this build (it can be replaced by a
//     test hook; GameScene.updateFog() after it is rendering-only and skipped).
//   * Hero.heroDamageIntRange -- not ported; the Body Slam branch refuses.
//   * hero.sprite.jump / zap visuals, WandOfBlastWave.BlastWave.blast and
//     PixelScene shake -- sprite/effect work. PixelScene::shake IS ported and
//     is called where Java calls it.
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

// Java: public static class DoubleJumpTracker extends FlavourBuff{}
// (HeroicLeap.java:136).
class DoubleJumpTracker : public buffs::FlavourBuff {
public:
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

// Java: public class HeroicLeap extends ArmorAbility (HeroicLeap.java:45).
class HeroicLeap : public ArmorAbility {
public:
	// Java's instance initializer: { baseChargeUse = 35f; } (:47-49).
	HeroicLeap();

	// Java (:51-54).
	spd::String targetingPrompt() override;

	// Java (:56-64).
	float chargeUse(Hero& hero) override;

	// Java (:143-146).
	std::vector<Talent> talents() override;

	const char* javaClassName() const override;
	const messages::MessageClass* messageClass() const override;

protected:
	// Java (:66-134). See the header note for the deferred armor refusal.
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
