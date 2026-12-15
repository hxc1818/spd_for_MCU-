// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Albino (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   Albino.java (52 lines)
//
// A Rat variant: the initializer only retunes inherited stats (HP = HT = 12,
// EXP 2, guaranteed MysteryMeat loot) and attackProc adds a chance to inflict
// Bleeding. Everything Rat defines -- defenseSkill 2, maxLvl 5, drRoll, the
// rat_ally save key -- is inherited untouched.
//
// spriteClass and loot stay dotted Java class names: the sprite package and
// MysteryMeat are unported, so Mob::createLoot() refuses the unknown item name
// loudly when it is reached.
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

class Albino : public Rat {
public:
	Albino();

	const char* javaClassName() const override;

	// Java: @Override public int attackProc(Char enemy, int damage) (:43-51)
	int32_t attackProc(Char* enemy, int32_t damage) override;
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
