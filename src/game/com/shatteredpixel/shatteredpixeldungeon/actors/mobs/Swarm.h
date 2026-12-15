// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Swarm (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   Swarm.java (156 lines)
//
// A flying mob that splits when it survives a hit. defenseProc() registers a
// clone on a free neighbouring cell, shares the remaining HP with it, and
// copies the buffs that survive a revive. `generation` counts the splits, is
// saved, and a restored swarm with generation > 0 grants no EXP.
//
// GUARDED (unported dependencies, documented at each site in the .cpp):
//   * Burning (:131-133) -- no C++ port; split() refuses loudly if one is
//     attached rather than silently dropping it.
//   * Pushing (:111) -- a visual-only effect actor; with the headless null
//     sprite Java's act() is a no-op, so it is skipped with a comment.
//   * GameScene.add(Mob, float) (:108) -- GameScene is ported as the M1
//     skeleton without that static, so its body is reproduced in
//     defenseProc(). The sprite add is rendering-only and skipped; with a
//     live scene the scheduler half (Actor.addDelayed + spendToWhole) runs.
//
// loot = PotionOfHealing.class (:53): the item IS ported in this tree
// (items/potions/generated_potions), so the dotted Java class name is stored.
// createLoot() then reaches Mob::createLoot()'s documented exotic-potion
// refusal, exactly like Java's potion-class loot.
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

class Swarm : public Mob {
public:
	Swarm();

	const char* javaClassName() const override;

	// Java: int generation = 0; (:59) -- package-private there, public here so
	// the save round-trip and tests can read it.
	int32_t generation = 0;

	// Java: @Override public void storeInBundle(Bundle bundle) (:63-67)
	void storeInBundle(spd::Bundle& bundle) const override;

	// Java: @Override public void restoreFromBundle(Bundle bundle) (:69-74)
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java: @Override public void die(Object cause) (:76-80). The cause
	// parameter is gone with Char's (Char.h).
	void die() override;

	// Java: @Override public int damageRoll() (:82-85)
	int32_t damageRoll() override;

	// Java: @Override public int defenseProc(Char enemy, int damage)
	// (:87-120)
	int32_t defenseProc(Char* enemy, int32_t damage) override;

	// Java: @Override public int attackSkill(Char target) (:122-125)
	int32_t attackSkill(Char* target) override;

	// Java: @Override public float lootChance() (:145-149)
	float lootChance() override;

	// Java: @Override public Item createLoot() (:151-155)
	spd::Ref<items::Item> createLoot() override;

private:
	// Java: private static final float SPLIT_DELAY = 1f; (:57)
	static constexpr float SPLIT_DELAY = 1.0f;

	// Java: private Swarm split() (:127-143)
	spd::Ref<Swarm> split();
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
