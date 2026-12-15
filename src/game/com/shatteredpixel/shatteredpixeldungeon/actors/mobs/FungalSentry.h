// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.FungalSentry
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   FungalSentry.java (122 lines)
//
// An immobile fungal miniboss turret: it never moves (getCloser/getFurther
// return false) but can attack along a magic-bolt line, always notices the
// hero (the Waiting state), and poisons what it hits. It is immune to poison
// and toxic gas.
//
// PORTED:
//   * the instance initializer (:34-47): HP 200, defenseSkill 12, EXP 10,
//     maxLvl -2, `state = WANDERING = new Waiting()`, IMMOVABLE/MINIBOSS;
//   * reset()/spawningWeight() (:49-57);
//   * getCloser()/getFurther() returning false (:59-67);
//   * damageRoll (:69-72), canAttack (:74-79), attackProc's Poison extend
//     (:83-87), attackSkill (:89-92);
//   * the ToxicGas/Poison immunities (:94-97);
//   * the Waiting inner class (:99-120).
//
// SEAMS / LIMITATIONS:
//   * getCloser()/getFurther() are C++ SHADOWS, not overrides: frozen Mob.h
//     declares both non-virtual (the same divergence as Mob::fixTime). The
//     Waiting state therefore inlines Java's continueWandering() with
//     getCloser() == false instead of reaching the shadow through the AI.
//   * attackProc needs a Ref<Char> for Buff::affect. A null enemy is Java's
//     NPE; an enemy with no shared owner is outside the port's ownership
//     contract and refuses loudly (Spinner::attackProc's rule).
//   * BuffIndicator icon()/desc() stay at Buff's defaults.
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

class FungalSentry : public Mob {
public:
	FungalSentry();

	const char* javaClassName() const override;

	// Java: @Override public boolean reset() (:49-52)
	bool reset() override;

	// Java: @Override public float spawningWeight() (:54-57)
	float spawningWeight() override;

	// Java: @Override protected boolean getCloser(int target) (:59-62).
	// C++ SHADOW of the non-virtual Mob::getCloser.
	bool getCloser(int target);

	// Java: @Override protected boolean getFurther(int target) (:64-67).
	// C++ SHADOW of the non-virtual Mob::getFurther.
	bool getFurther(int target);

	// Java: @Override public int damageRoll() (:69-72)
	int32_t damageRoll() override;

	// Java: @Override protected boolean canAttack( Char enemy ) (:74-79)
	bool canAttack(Char* enemy) override;

	// Java: @Override public int attackProc(Char enemy, int damage) (:83-87)
	int32_t attackProc(Char* enemy, int32_t damage) override;

	// Java: @Override public int attackSkill( Char target ) (:89-92)
	int32_t attackSkill(Char* target) override;

	// Java: Char.throwItems() (Char.java:211-226), called from Char::act()
	// because this mob is IMMOVABLE. Reproduced for the representable state
	// (no heap on the cell); a HEAP-typed heap refuses at the unported drop.
	void throwItems() override;

	// Java: private class Waiting extends Mob.Wandering (:99-120)
	class Waiting : public Mob::Wandering {
	public:
		explicit Waiting(FungalSentry& s) : Mob::Wandering(s), sentry_(s) {}

		bool act(bool enemyInFOV, bool justAlerted) override;

	protected:
		bool noticeEnemy() override;

	private:
		FungalSentry& sentry_;
	};
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
