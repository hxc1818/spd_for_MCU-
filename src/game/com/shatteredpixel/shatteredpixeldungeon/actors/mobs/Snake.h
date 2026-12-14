// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Snake (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   Snake.java (72 lines)
//
// A weak early melee mob: the field block plus damageRoll/attackSkill, and a
// defenseVerb override whose guide-page notification is guarded (Document,
// Badges and GameScene are unported). spriteClass is the dotted Java class
// name; loot stays null because Java assigns Generator.Category.SEED, an enum
// Mob.h documents as not representable yet (only dotted CLASS names are).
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

class Snake : public Mob {
public:
	Snake();

	const char* javaClassName() const override;

	// Java: @Override public int damageRoll() (:48-51)
	int32_t damageRoll() override;

	// Java: @Override public int attackSkill(Char target) (:53-56)
	int32_t attackSkill(Char* target) override;

	// Java: @Override public String defenseVerb() (:60-71)
	spd::String defenseVerb() override;
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
