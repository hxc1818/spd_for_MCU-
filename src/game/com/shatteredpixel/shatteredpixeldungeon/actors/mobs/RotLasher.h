// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.RotLasher
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   RotLasher.java (133 lines)
//
// An immobile plant miniboss guarding the Rotberry heart: it waits in place
// (Waiting is a Mob.Wandering that spends an extra TICK when it notices an
// enemy), regenerates 5 HP per turn while no enemy is adjacent, applies
// Cripple for 2 turns on every hit, and is destroyed outright by fire.
//
// PORTED:
//   * the instance initializer (:39-55, :121-123): HP/HT 80, defenseSkill 0,
//     EXP 1, Generator.Category.SEED loot at 0.75f, WANDERING = Waiting,
//     viewDistance 1, IMMOVABLE/MINIBOSS and the ToxicGas immunity;
//   * act() (:57-64): the adjacency-gated 5-HP regeneration;
//   * damage() (:66-74): a Burning source destroys instead of damaging;
//   * attack() (:76-82): the Rotberry quest-score penalty against the hero;
//   * attackProc() (:84-89): Cripple at 2f. Java calls super.attackProc()
//     twice (once to fold the first result, once as the return value); that
//     oddity is reproduced verbatim;
//   * reset()/getCloser()/getFurther() (:91-104);
//   * damageRoll()/attackSkill()/drRoll() (:106-119);
//   * Waiting::noticeEnemy() (:125-132).
//
// SEAMS / LIMITATIONS:
//   * sprite.showStatusWithIcon() (:60) and sprite.die() (:70) are
//     CharSprite/FloatingText visuals. With the headless null sprite they are
//     skipped; a real sprite refuses loudly.
//   * getCloser()/getFurther() are C++ SHADOWS, not overrides: the frozen
//     Mob.h declares both non-virtual, so Mob's own AI calls bypass them
//     (Mob.h documents the same divergence for fixTime/beckon). The
//     IMMOVABLE property keeps them out of the movement path in practice.
//   * attack(Char, float, float, float) is likewise a SHADOW of the
//     non-virtual Char::attack.
//   * throwItems(): Char::throwItems() is a loud refusal for the whole body.
//     This override reproduces Java's exact behaviour for the representable
//     states (no heap on the cell, or a non-HEAP heap) and refuses at the
//     unported drop, exactly like DemonSpawner's.
//
// The class registers itself by hand in RotLasher.cpp, so the generated save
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

class RotLasher : public Mob {
public:
	RotLasher();

	const char* javaClassName() const override;

	// Java: @Override protected boolean act() (:57-64)
	bool act() override;

	// Java: @Override public void damage(int dmg, Object src) (:66-74)
	void damage(int32_t dmg, const Char::DamageSource& src) override;

	// Java: @Override public boolean attack(Char enemy, float dmgMulti,
	// float dmgBonus, float accMulti) (:76-82).
	// C++ SHADOW of the non-virtual Char::attack (see the header note).
	bool attack(Char* enemy, float dmgMulti, float dmgBonus, float accMulti);

	// Java: @Override public int attackProc(Char enemy, int damage) (:84-89)
	int32_t attackProc(Char* enemy, int32_t damage) override;

	// Java: @Override public boolean reset() (:91-94)
	bool reset() override;

	// Java: @Override protected boolean getCloser(int target) (:96-99).
	// C++ SHADOW of the non-virtual Mob::getCloser (see the header note).
	bool getCloser(int target);

	// Java: @Override protected boolean getFurther(int target) (:101-104).
	// C++ SHADOW of the non-virtual Mob::getFurther.
	bool getFurther(int target);

	// Java: @Override public int damageRoll() (:106-109)
	int32_t damageRoll() override;

	// Java: @Override public int attackSkill(Char target) (:111-114)
	int32_t attackSkill(Char* target) override;

	// Java: @Override public int drRoll() (:116-119)
	int32_t drRoll() override;

	// Java: private class Waiting extends Mob.Wandering (:125-132)
	class Waiting : public Mob::Wandering {
	public:
		// Defined in RotLasher.cpp: the RotLasher-to-Mob reference conversion
		// is written where RotLasher is a complete type.
		explicit Waiting(RotLasher& lasher);

	protected:
		bool noticeEnemy() override;

	private:
		RotLasher& lasher_;
	};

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
