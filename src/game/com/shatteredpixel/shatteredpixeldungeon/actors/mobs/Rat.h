// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Rat (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   Rat.java (82 lines)
//
// A small melee mob: field block, act()'s Ratmogrify guard (the ability is
// unported, so the branch is unreachable), damageRoll/attackSkill/drRoll and
// the rat_ally save key. EXP, loot and lootChance stay at Mob's defaults
// because Java does not set them.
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

class Rat : public Mob {
public:
	Rat();

	const char* javaClassName() const override;

	// Java: @Override protected boolean act() (:42-52). The body is guarded
	// by an unported dependency; see Rat.cpp.
	bool act() override;

	// Java: @Override public int damageRoll() (:54-57)
	int32_t damageRoll() override;

	// Java: @Override public int attackSkill(Char target) (:59-62)
	int32_t attackSkill(Char* target) override;

	// Java: @Override public int drRoll() (:64-67)
	int32_t drRoll() override;

	// Java: @Override public void storeInBundle(Bundle bundle) (:71-75)
	void storeInBundle(spd::Bundle& bundle) const override;

	// Java: @Override public void restoreFromBundle(Bundle bundle) (:77-81)
	void restoreFromBundle(spd::Bundle& bundle) override;
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
