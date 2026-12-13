// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Gnoll (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   Gnoll.java (58 lines)
//
// A plain melee mob: field block only, plus damageRoll/attackSkill/drRoll.
// spriteClass and loot are the dotted Java class names (sprites and items are
// unported); lootChance_ is Java's protected float lootChance field (the
// trailing underscore is Mob.h's documented field/method collision).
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

class Gnoll : public Mob {
public:
	Gnoll();

	const char* javaClassName() const override;

	// Java: @Override public int damageRoll() (:44-47)
	int32_t damageRoll() override;

	// Java: @Override public int attackSkill(Char target) (:49-52)
	int32_t attackSkill(Char* target) override;

	// Java: @Override public int drRoll() (:54-57)
	int32_t drRoll() override;
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
