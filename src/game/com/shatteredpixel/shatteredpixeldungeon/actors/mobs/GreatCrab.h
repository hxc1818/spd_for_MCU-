// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GreatCrab (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   GreatCrab.java (135 lines)
//
// The sewers miniboss that guards the Ghost's third quest: a Crab with a hard
// shell that blocks the hero's wand damage and its current target's melee.
//
// PORTED:
//   * the instance initializer (:42-58), including the private Wandering state
//     and the MINIBOSS property;
//   * getCloser's slow-crab step budget (:62-73);
//   * damage()'s wand/ClericSpell block (:75-92): the condition, the
//     quest-score penalty and the fall-through to Mob::damage;
//   * defenseSkill()'s melee block (:94-112): INFINITE_EVASION against the
//     crab's current target, with the same score penalty for the hero;
//   * die()'s super call (:114-119); the Ghost quest tail is a documented
//     no-op (see the .cpp -- Ghost is unported, so Quest.process's guard can
//     never hold, the Monk/Imp rule).
//
// GUARDED, LOUD: the sprite status/floating text and the parry sound in both
// blocks are sprite/audio-side; with the headless null sprite they are skipped,
// and a real sprite refuses loudly (each site names its Java lines).
//
// The loot line `loot = new MysteryMeat().quantity(2)` is the Item-instance form
// Mob cannot represent and MysteryMeat is unported: the Class slot keeps the
// dotted name (the Eye/Dewdrop convention) and createLoot() refuses there.
//
// C++ SHADOW, NOT AN OVERRIDE: Mob::getCloser(int) is non-virtual in the frozen
// Mob.h, so calls through a Mob-typed expression skip the step budget where
// Java's virtual dispatch would run it. Direct calls on a GreatCrab dispatch
// here (the Scorpio/DM201 convention).
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Crab.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

class GreatCrab : public Crab {
public:
	GreatCrab();

	const char* javaClassName() const override;

	// Java: private int moving = 0; (:60). Private in Java, public here
	// because the unit test reads and sets it -- the port exposes
	// Java-private state when a test needs it (compare Guard::chainsUsed).
	int32_t moving = 0;

	// Java: @Override protected boolean getCloser( int target ) (:62-73)
	// C++ SHADOW of the non-virtual Mob::getCloser (see the header note).
	bool getCloser(int target);

	// Java: @Override public void damage( int dmg, Object src ) (:75-92)
	void damage(int32_t dmg, const Char::DamageSource& src) override;

	// Java: @Override public int defenseSkill( Char enemy ) (:94-112)
	int32_t defenseSkill(Char* enemy) override;

	// Java: @Override public void die( Object cause ) (:114-119)
	void die() override;

	// Java: protected class Wandering extends Mob.Wandering (:121-134)
	class Wandering : public Mob::Wandering {
	public:
		explicit Wandering(GreatCrab& crab) : Mob::Wandering(crab) {}
		int randomDestination() override;
	};
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
