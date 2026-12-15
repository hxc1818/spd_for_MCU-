// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.RotHeart
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   RotHeart.java (140 lines)
//
// The immobile heart of the Rotberry encounter: it never moves, clears its
// alert flag every turn, belches ToxicGas whenever it is hit (less gas in an
// enclosed space), and takes extra "damage" from fire -- a Burning source
// destroys it outright. Its own destruction also kills every RotLasher on the
// level, and its death is meant to drop the Rotberry seed.
//
// PORTED:
//   * the instance initializer (:39-52, :136-138): HP/HT 80, defenseSkill 0,
//     EXP 4, PASSIVE, IMMOVABLE/MINIBOSS/STATIC and the ToxicGas immunity;
//   * act() (:54-58): alerted = false before Mob.act;
//   * damage() (:60-69): a Burning source destroys instead of damaging;
//   * defenseProc() (:71-84): the open-neighbour count and the ToxicGas seed
//     of 5 + 3*openNearby, then Mob.defenseProc;
//   * beckon() (:86-89): does nothing;
//   * getCloser() (:91-94): always false;
//   * destroy() (:96-106): Mob.destroy, then die() for every RotLasher in the
//     level's mob snapshot;
//   * die() (:108-114): Mob.die, then the Rotberry seed drop and the +2000
//     quest score;
//   * reset()/damageRoll()/attackSkill()/drRoll() (:116-134).
//
// SEAMS / LIMITATIONS:
//   * sprite.die() (:65) is a CharSprite visual: skipped with the headless
//     null sprite, refused loudly with a real one.
//   * The ToxicGas seed's GameScene.add() is Actor.add plus the blob sprite.
//     The actor half is ported; a non-null GameScene refuses at the unported
//     sprite half (Elemental's precedent).
//   * Bestiary.skipCountingEncounters (:99, :105) is unported bookkeeping, so
//     the two assignments are skipped; the RotLasher loop between them is
//     ported exactly.
//   * die()'s `new Rotberry.Seed()` (:111) has no port (there is no
//     plants/Rotberry.h), and Dungeon.level.drop is a loud stub. Java adds the
//     +2000 quest score AFTER the drop, so the score is not applied before
//     the refusal (Elemental::NewbornFireElemental::die()'s precedent).
//   * beckon()/getCloser() are C++ SHADOWS, not overrides: frozen Mob.h
//     declares both non-virtual (Mob.h documents the same divergence for
//     fixTime).
//   * throwItems(): Char::throwItems() is a loud refusal for the whole body.
//     This override reproduces Java's exact behaviour for the representable
//     states and refuses at the unported drop, like DemonSpawner's.
//
// The class registers itself by hand in RotHeart.cpp, so the generated save
// registry drops its stub.
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

class RotHeart : public Mob {
public:
	RotHeart();

	const char* javaClassName() const override;

	// Java: @Override protected boolean act() (:54-58)
	bool act() override;

	// Java: @Override public void damage(int dmg, Object src) (:60-69)
	void damage(int32_t dmg, const Char::DamageSource& src) override;

	// Java: @Override public int defenseProc(Char enemy, int damage)
	// (:71-84)
	int32_t defenseProc(Char* enemy, int32_t damage) override;

	// Java: @Override public void beckon(int cell) (:86-89) -- does nothing.
	// C++ SHADOW of the non-virtual Mob::beckon.
	void beckon(int32_t cell);

	// Java: @Override protected boolean getCloser(int target) (:91-94).
	// C++ SHADOW of the non-virtual Mob::getCloser.
	bool getCloser(int target);

	// Java: @Override public void destroy() (:96-106)
	void destroy() override;

	// Java: @Override public void die(Object cause) (:108-114). The cause is
	// gone with Char's parameterless die() (Char.h).
	void die() override;

	// Java: @Override public boolean reset() (:116-119)
	bool reset() override;

	// Java: @Override public int damageRoll() (:121-124)
	int32_t damageRoll() override;

	// Java: @Override public int attackSkill(Char target) (:126-129)
	int32_t attackSkill(Char* target) override;

	// Java: @Override public int drRoll() (:131-134)
	int32_t drRoll() override;

protected:
	// Java: Char.throwItems() (:211-226), reached from Char.act() because this
	// mob is IMMOVABLE. Reproduced for the representable state (no heap on
	// the cell); a heap refuses at the unported drop.
	void throwItems() override;
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
