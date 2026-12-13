// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Crab (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   Crab.java (59 lines)
//
// A plain melee mob like Gnoll, but with baseSpeed = 2, so it is also the
// pilot that exercises Char::speed()'s baseSpeed factor. spriteClass and loot
// are the dotted Java class names (sprites and items are unported).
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

class Crab : public Mob {
public:
	Crab();

	const char* javaClassName() const override;

	// Java: @Override public int damageRoll() (:45-48)
	int32_t damageRoll() override;

	// Java: @Override public int attackSkill(Char target) (:50-53)
	int32_t attackSkill(Char* target) override;

	// Java: @Override public int drRoll() (:55-58)
	int32_t drRoll() override;
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
