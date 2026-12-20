// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.RipperDemon (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   RipperDemon.java (301 lines)
//
// A fast demonic ambusher whose Hunting state can LEAP across the room. When
// its leap cooldown is ready and the enemy is at least 3 cells away, it aims a
// Ballistica at where the enemy is moving (the last seen position decides the
// flank), spends a delay bounded by its own attack delay, and on the next turn
// jumps to the collision cell: an opposing char there is bitten with infinite
// accuracy and catches Bleeding for 3/4 of a damage roll, and the demon lands
// on a free neighbour when the victim blocks the landing cell.
//
// PORTED IN FULL (logic identical):
//   * the instance initializer (:47-63): stats, viewDistance = Light.DISTANCE,
//     EXP/maxLvl, the replaced Hunting state, baseSpeed, DEMONIC + UNDEAD;
//   * spawningWeight/damageRoll/attackSkill/attackDelay/drRoll (:65-88);
//   * the last_enemy_pos/leap_pos/leap_cd save keys (:90-108);
//   * act()'s WANDERING leap reset, cooldown tick (skipped while paralysed)
//     and lastEnemyPos bookkeeping (:112-132);
//   * the whole Hunting.act (:138-299): the leap execution (Ballistica
//     collision, landing-cell search, bite + Bleeding, Pushing, occupyCell,
//     next()), the melee branch, recent-attacker target swap, lost-enemy
//     fallback, leap preparation (CIRCLE8 flank aim, Ballistica retry aimed
//     directly at the enemy, gated delay, hero interrupt) and the walk/reroll
//     tail.
//
// SEAMS / LIMITATIONS (unported dependencies, named at each site in the .cpp):
//   * CharSprite/RipperSprite and Sample: the sprite package and audio are
//     unported, so the headless null sprite takes every Java visual branch's
//     no-op form (the animation is skipped and the jump callback's gameplay
//     runs immediately). A non-null sprite refuses loudly instead of guessing.
//   * Pushing: a visual-only actor; skipped with the null sprite (Java's own
//     Pushing.act does nothing when the sprite has no parent).
//   * GLog/Messages: message only, skipped. GameScene.targetedCell is called
//     (a no-op without a scene), and Dungeon.hero.interrupt() (the gameplay
//     effect of that block) is called.
//   * Light: the buff is delivered by Wave 22A; the constructor reads
//     Light::DISTANCE, exactly like Java.
//
// The class registers itself by hand in RipperDemon.cpp, so the generated save
// registry drops its stub.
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

class RipperDemon : public Mob {
public:
	RipperDemon();

	const char* javaClassName() const override;

	// Java: @Override public float spawningWeight() (:65-68)
	float spawningWeight() override;

	// Java: @Override public int damageRoll() (:70-73)
	int32_t damageRoll() override;

	// Java: @Override public int attackSkill(Char target) (:75-78)
	int32_t attackSkill(Char* target) override;

	// Java: @Override public float attackDelay() (:80-83)
	float attackDelay() override;

	// Java: @Override public int drRoll() (:85-88)
	int32_t drRoll() override;

	// Java: @Override public void storeInBundle(Bundle bundle) (:94-100)
	void storeInBundle(spd::Bundle& bundle) const override;

	// Java: @Override public void restoreFromBundle(Bundle bundle) (:102-108)
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java: @Override protected boolean act() (:112-132)
	bool act() override;

	// Java: private int lastEnemyPos = -1; (:110)
	int32_t lastEnemyPos = -1;

	// Java: private int leapPos = -1; (:134) / private float leapCooldown = 0;
	// (:135). Private in Java, public here because the unit test must read and
	// set them -- the port exposes Java-private state when a test needs it
	// (compare Guard::chainsUsed, Golem::teleporting).
	int32_t leapPos = -1;
	float leapCooldown = 0.0f;

	// Java: public class Hunting extends Mob.Hunting (:138-299). A C++
	// override of the virtual Mob::Hunting::act(), not a shadow.
	class Hunting : public Mob::Hunting {
	public:
		explicit Hunting(RipperDemon& r) : Mob::Hunting(r), ripper_(r) {}
		bool act(bool enemyInFOV, bool justAlerted) override;

	private:
		// mob_ is already the Mob& base; RipperDemon& is kept to reach the
		// leap fields and RipperDemon's own methods without a cast.
		RipperDemon& ripper_;
	};
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
