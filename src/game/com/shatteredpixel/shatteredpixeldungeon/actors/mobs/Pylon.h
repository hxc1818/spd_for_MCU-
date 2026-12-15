// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Pylon (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   Pylon.java (236 lines)
//
// An immobile, inorganic Caves boss minion. It starts NEUTRAL, PASSIVE and
// invulnerable to everything; activate() turns it into an ENEMY and from then
// on every act() shocks a rotating pair of neighbouring cells (three under
// STRONGER_BOSSES) for NormalIntRange(10, 20) Electricity damage, advancing
// targetNeighbor each turn. Its HP is 50 (80 under the challenge) and incoming
// hits above 14 are compressed quadratically, so big hits cannot skip the
// fight. LockedFloor time is credited from the damage it takes.
//
// PORTED IN FULL (logic identical):
//   * the instance initializer (:51-67): challenge-aware HP/HT, maxLvl -2,
//     MINIBOSS/BOSS_MINION/INORGANIC/ELECTRIC/IMMOVABLE/STATIC, PASSIVE and
//     NEUTRAL, then the targetNeighbor Random.Int(8) field initializer (:69,
//     Java runs it after the initializer block);
//   * act() (:71-133): the FOV refresh, throwItems(), chooseEnemy/enemySeen,
//     the NEUTRAL early spend, the shock-cell ring, the heroFOV visibility
//     test, the shock loop and the targetNeighbor rotation;
//   * shockChar() (:135-149): the DM300 exclusion, the random damage and the
//     boss-challenge Statistics penalty;
//   * activate() (:151-155), beckon() (:164-167), description() (:169-176),
//     interact() (:178-181), add() (:183-190), isInvulnerable() (:192-196);
//   * damage() (:198-211): the quadratic compression and the LockedFloor
//     credit (dmg/2 under STRONGER_BOSSES, dmg otherwise);
//   * storeInBundle/restoreFromBundle (:219-234) with Java's keys and order
//     (alignment is restored BEFORE super, target_neighbour after).
//
// SEAMS / LIMITATIONS (each named at its site in the .cpp):
//   * PylonSprite/CharSprite -- the sprite package is unported. Every visual
//     call is guarded by a null sprite; a real sprite refuses loudly. Java's
//     sprite() override (which activates the PylonSprite) is not represented:
//     Mob::sprite() itself is a loud refusal in this build.
//   * Lightning/CellEmitter/SparkParticle/Sample in act() and the sprite
//     flash in shockChar() are unported VFX/SFX with no game-state effect.
//   * DM300 is unported; the `instanceof DM300` exclusion is an exact dotted-
//     name compare (the -fno-rtti class identity), which no instance can
//     satisfy yet.
//   * CavesBossLevel::eliminatePylon() in die() is unported: a non-Caves
//     level is Java's ClassCastException, a CavesBossLevel refuses loudly at
//     the missing method.
//   * Dungeon.fail(DM300.class) and GLog.n(...) in the dead-hero tail are
//     unported and refuse where Java touches them.
//
// NAME DEVIATIONS: none. Java's private targetNeighbor is public here so the
// unit test can pin the rotation deterministically (the Goo convention).
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

class Pylon : public Mob {
public:
	Pylon();

	const char* javaClassName() const override;

	// Java: private int targetNeighbor = Random.Int(8); (:69)
	int32_t targetNeighbor = 0;

	// Java: @Override protected boolean act() (:71-133)
	bool act() override;

	// Java: public void activate() (:151-155)
	void activate();

	// Java: @Override public void beckon(int cell) (:164-167) -- does
	// nothing. C++ SHADOW of the non-virtual Mob::beckon.
	void beckon(int32_t cell);

	// Java: @Override public String description() (:169-176)
	spd::String description() override;

	// Java: @Override public boolean interact(Char c) (:178-181). Char has no
	// interact() in the port (Char.h), so this is a plain member, not an
	// override.
	bool interact(Char* c);

	// Java: @Override public boolean add(Buff buff) (:183-190)
	bool add(const spd::Ref<buffs::Buff>& buff) override;

	// Java: @Override public boolean isInvulnerable(Class effect) (:192-196)
	bool isInvulnerable(const char* effect) override;

	// Java: @Override public void damage(int dmg, Object src) (:198-211)
	void damage(int32_t dmg, const Char::DamageSource& src) override;

	// Java: @Override public void die(Object cause) (:213-217). The cause
	// is gone with Char's parameterless die(); the CavesBossLevel tail is
	// guarded (see the header note).
	void die() override;

	// Java: @Override public void storeInBundle(Bundle bundle) (:222-227)
	void storeInBundle(spd::Bundle& bundle) const override;

	// Java: @Override public void restoreFromBundle(Bundle bundle) (:229-234)
	void restoreFromBundle(spd::Bundle& bundle) override;

protected:
	// Java: Char.throwItems() (:211-226), reached from act() because this mob
	// is IMMOVABLE. Reproduced for the representable state (no heap on the
	// cell); a heap refuses at the unported drop.
	void throwItems() override;

private:
	// Java: private void shockChar(Char ch) (:135-149)
	void shockChar(Char* ch);
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
