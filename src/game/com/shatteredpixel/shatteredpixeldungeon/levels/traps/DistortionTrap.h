// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.traps.
// DistortionTrap (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/traps/
//   DistortionTrap.java (163 lines)
//
// DistortionTrap teleports a handful of mobs onto the free cells around it.
//
// PORTED:
//   * the instance initializer (:57-60): color = TEAL, shape = LARGE_DOT;
//   * the mob count (:65-71): 3, sometimes 4, sometimes 5;
//   * the candidate collection (:73-89): the eight NEIGHBOURS8 cells with no
//     char and (passable || avoid), then Random.index + ArrayList.remove until
//     the count is spent;
//   * the summon table (:93-132):
//       - #1 (and only #1): a 1% RatKing on every depth but 5, otherwise the
//         depth's normal rotation (a random non-boss floor, first entry);
//       - #2: Wraith.spawnAt (which places itself), else Piranha.random(),
//         a Mimic that stops hiding, or Statue.random(false);
//       - #3/#5/default: the normal rotation;
//       - #4: a random MobSpawner.RARE_ALTS value;
//   * the LARGE/space check (:134-136), maxLvl (:138), the PASSIVE-preserving
//     state (:139-141), pos (:142) and GameScene.add(mob, DELAY) (:143);
//   * the post-spawn pass (:147-160): re-trigger a trap under each new mob
//     (disarm/reveal/activate), then ScrollOfTeleportation.appear and
//     Level.occupyCell.
//
// GameScene.add(Mob, float) has no M1 port, so its body is reproduced inline
// exactly as FlockTrap.cpp does (mobs.add, the ceil() delay, and -- only when a
// scene exists -- addDelayed + spendToWhole).
//
// GUARDED (unported dependencies, loud):
//   * RatKing (:100): not ported. Reached only on the 1% roll, so the port
//     refuses at exactly that point instead of silently substituting a mob.
//   * a rotation / RARE_ALTS entry that is not ported yet: its generated
//     registry stub aborts in the factory (the standard unported-class guard),
//     so the summon fails loudly rather than dropping a mob.
//   * Bestiary (:154-155): the hero's journal is unported. With no hero there
//     is nothing to update (Trap::trigger's policy); with one it refuses.
//
// A null Dungeon.level is Java's NPE and is raised as NullPointerException;
// the boolean[] reads are checked like Java's array bounds.
//
// The class registers itself by hand in DistortionTrap.cpp, so the generated
// save registry drops its stub.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/Trap.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace traps {

class DistortionTrap : public Trap {
public:
	// Java's instance initializer (:57-60).
	DistortionTrap();

	// Java: @Override public void activate() (:62-162).
	void activate() override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;

private:
	// Java (:55): private static final float DELAY = 2f;
	static constexpr float DELAY = 2.0f;
};

}  // namespace traps
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
