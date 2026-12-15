// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.FetidRat (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   FetidRat.java (111 lines)
//
// The sewers miniboss that guards the Ghost's first quest: a Rat with more HP,
// a StenchGas trail on defense and an Ooze proc on attack.
//
// PORTED:
//   * the instance initializer (:39-52), including the private Wandering state
//     (its randomDestination picks the closer of two draws) and the MINIBOSS +
//     DEMONIC properties;
//   * attackSkill/attackProc/defenseProc/drRoll (:54-84);
//   * the StenchGas immunity (:108-110);
//   * die()'s super call (:86-91); the Ghost quest tail is a documented no-op
//     (see the .cpp -- Ghost and its quest are unported, so Quest.process's
//     `spawned && given && !processed` guard can never hold, the Monk/Imp rule).
//
// GUARDED, LOUD (each site in the .cpp names its Java lines):
//   * defenseProc's GameScene.add sprite half when a scene exists (the headless
//     build has none); the Blob.seed + Actor.add halves are real.
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Rat.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

class FetidRat : public Rat {
public:
	FetidRat();

	const char* javaClassName() const override;

	// Java: @Override public int attackSkill( Char target ) (:54-57)
	int32_t attackSkill(Char* target) override;

	// Java: @Override public int drRoll() (:59-62)
	int32_t drRoll() override;

	// Java: @Override public int attackProc( Char enemy, int damage )
	// (:64-76)
	int32_t attackProc(Char* enemy, int32_t damage) override;

	// Java: @Override public int defenseProc( Char enemy, int damage )
	// (:78-84)
	int32_t defenseProc(Char* enemy, int32_t damage) override;

	// Java: @Override public void die( Object cause ) (:86-91)
	void die() override;

	// Java: protected class Wandering extends Mob.Wandering (:93-106)
	class Wandering : public Mob::Wandering {
	public:
		explicit Wandering(FetidRat& rat) : Mob::Wandering(rat) {}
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
