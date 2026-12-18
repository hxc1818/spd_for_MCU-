// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.CausticSlime (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   CausticSlime.java (63 lines)
//
// A Slime variant: the instance initializer swaps in the CausticSlime sprite
// and marks the mob ACIDIC, attackProc may coat the enemy in Ooze, and
// rollToDropLoot adds a GooBlob drop on top of the inherited loot roll.
// Everything Slime defines (HP/HT 20, defenseSkill 5, EXP 4, maxLvl 9, the
// damage curve, lootChance, createLoot) is inherited untouched.
// The GooBlob drop uses the real Level::drop; Heap.sprite.drop is VFX only.
//
// DISPATCH NOTE: Mob::rollToDropLoot() is virtual, so the override below is a
// real C++ override: both direct calls on a CausticSlime and Mob::die()'s
// internal call dispatch here.
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Slime.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

class CausticSlime : public Slime {
public:
	CausticSlime();

	const char* javaClassName() const override;

	// Java: @Override public int attackProc(Char enemy, int damage) (:41-49)
	int32_t attackProc(Char* enemy, int32_t damage) override;

	// Java: @Override public void rollToDropLoot() (:51-62)
	void rollToDropLoot() override;
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
