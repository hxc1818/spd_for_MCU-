// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DemonSpawner
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   DemonSpawner.java (176 lines)
//
// An immobile miniboss that periodically births a RipperDemon on a free
// neighbouring cell (60 turns, shortened on floors deeper than 21) and drops
// a PotionOfHealing when it dies. Damage both hurts it and shortens the next
// spawn; incoming hits above 19 are compressed by the quadratic formula, so
// large hits cannot skip the cooldown entirely.
//
// PORTED IN FULL (logic identical):
//   * the instance initializer (:43-61): stats, PASSIVE state, the
//     PotionOfHealing loot, IMMOVABLE/MINIBOSS/DEMONIC/STATIC;
//   * drRoll() (:63-66);
//   * act() (:83-131): the spawner statistic, the AscensionChallenge clamp,
//     the cooldown tick and floor clamp, the neighbour search, the RipperDemon
//     spawn (position, HUNTING state, GameScene.add(spawn, 1) bookkeeping,
//     occupyCell), the depth-scaled cooldown and the Mob.act tail;
//   * damage() (:133-142): the 20+ compression and the cooldown drain;
//   * landmark() (:144-147);
//   * die() (:149-157): the spawner statistic and the loot-bearing Mob.die;
//   * the spawn_cooldown/spawn_recorded save keys (:159-174).
//
// SEAMS / LIMITATIONS (unported dependencies, named at each site in the .cpp):
//   * beckon(int) is a C++ SHADOW, not an override: the frozen Mob.h declares
//     beckon() non-virtual. Direct calls on a DemonSpawner dispatch to the
//     empty Java override; Mob-typed calls skip it (Mob.h documents the same
//     class of divergence for fixTime).
//   * Notes.remove(landmark()) in die() and GLog.h(...) are unported
//     journal/message work; the gameplay counter Statistics.spawnersAlive is
//     ported. Dungeon::resetLevel skips Notes.reset() the same way.
//   * Dungeon.hero in act(): with no hero Java would NPE; the port treats the
//     buff query as "hero has nothing" (the Mob.h headless policy), and a
//     hero that DOES carry AscensionChallenge is clamped exactly like Java.
//   * SpawnerSprite/Pushing in act(), and Heap.drop in throwItems(), refuse
//     loudly when their unported branch is actually reached.
//
// The class registers itself by hand in DemonSpawner.cpp, so the generated
// save registry drops its stub.
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

class DemonSpawner : public Mob {
public:
	DemonSpawner();

	const char* javaClassName() const override;

	// Java: @Override public int drRoll() (:63-66)
	int32_t drRoll() override;

	// Java: @Override public void beckon(int cell) (:68-71) -- does nothing.
	// C++ SHADOW of the non-virtual Mob::beckon (see the header note).
	void beckon(int32_t cell);

	// Java: @Override public boolean reset() (:73-76)
	bool reset() override;

	// Java: @Override protected boolean act() (:83-131)
	bool act() override;

	// Java: @Override public void damage(int dmg, Object src) (:133-142)
	void damage(int32_t dmg, const Char::DamageSource& src) override;

	// Java: @Override public Notes.Landmark landmark() (:144-147)
	// Java returns Notes.Landmark.DEMON_SPAWNER; Notes is unported, so the
	// port returns its dotted name (the Mob::landmark convention).
	const char* landmark() override;

	// Java: @Override public void die(Object cause) (:149-157). The cause is
	// gone with Char's parameterless die() (Char.h).
	void die() override;

	// Java: @Override public void storeInBundle(Bundle bundle) (:162-167)
	void storeInBundle(spd::Bundle& bundle) const override;

	// Java: @Override public void restoreFromBundle(Bundle bundle) (:169-174)
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java: private float spawnCooldown = 0; (:78). Private in Java, public
	// here because the unit test must read and set it -- the port exposes
	// Java-private state when a test needs it (compare Guard::chainsUsed).
	float spawnCooldown = 0.0f;

	// Java: public boolean spawnRecorded = false; (:81)
	bool spawnRecorded = false;

protected:
	// Java: Char.throwItems() (:211-226), reached from Char.act() because
	// this mob is IMMOVABLE. Reproduced for the representable state (no heap
	// on the cell); a heap refuses at the unported drop.
	void throwItems() override;
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
