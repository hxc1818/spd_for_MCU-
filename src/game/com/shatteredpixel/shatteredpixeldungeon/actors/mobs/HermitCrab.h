// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.HermitCrab
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   HermitCrab.java (54 lines)
//
// A slower, tougher Crab that drops more meat and a guaranteed piece of armor
// when the hero is not over-levelled for it.
//
// PORTED:
//   * the instance initializer (:30-38): HP 25, baseSpeed 1, lootChance 0.5;
//   * drRoll() (:49-52): Crab's roll plus a flat 2;
//   * rollToDropLoot()'s structure (:40-47): the hero-level gate, then the
//     armor drop.
//
// SEAMS / LIMITATIONS:
//   * rollToDropLoot() needs Dungeon.hero. With no hero Java NPEs at
//     Dungeon.hero.lvl; the port throws the same NullPointerException (the
//     policy Mob::rollToDropLoot documents). When the gate is open, the
//     drop goes through Level::drop, which is a loud stub in this build, and
//     the heap's sprite drop is rendering-only.
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Crab.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

class HermitCrab : public Crab {
public:
	HermitCrab();

	const char* javaClassName() const override;

	// Java: @Override public void rollToDropLoot() (:40-47)
	void rollToDropLoot() override;

	// Java: @Override public int drRoll() (:49-52)
	int32_t drRoll() override;
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
