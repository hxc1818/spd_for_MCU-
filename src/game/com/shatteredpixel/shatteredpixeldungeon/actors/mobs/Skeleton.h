// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Skeleton (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   Skeleton.java (166 lines)
//
// A melee UNDEAD/INORGANIC mob that explodes on death: every living neighbour
// takes NormalIntRange(6,12) damage, reduced by two DR rolls. Its limited
// WEAPON drop becomes 1/3 as likely per SKELE_WEP drop.
//
// GUARDED (unported dependencies, documented at each site in the .cpp):
//   * die()'s Chasm cause check -- the cause parameter is gone with Char's
//     signature, and nothing in this build can carry that cause.
//   * die()'s AscensionChallenge.statModifier, RockArmor, Earthroot Armor,
//     ShieldOfLight tracker/talent, HolyWard and the heroKilled tail
//     (Dungeon.fail/GLog) -- the modifier-1 path is ported; each unported
//     branch refuses loudly if a test double or hero could reach it.
//   * die()'s bone sound -- audio only, skipped.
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

class Skeleton : public Mob {
public:
	Skeleton();

	const char* javaClassName() const override;

	// Java: @Override public int damageRoll() (:65-68)
	int32_t damageRoll() override;

	// Java: @Override public void die(Object cause) (:70-141). The cause
	// parameter is gone with Char's (Char.h); see Skeleton.cpp.
	void die() override;

	// Java: @Override public float lootChance() (:143-148)
	float lootChance() override;

	// Java: @Override public Item createLoot() (:150-154)
	spd::Ref<items::Item> createLoot() override;

	// Java: @Override public int attackSkill(Char target) (:156-159)
	int32_t attackSkill(Char* target) override;

	// Java: @Override public int drRoll() (:161-164)
	int32_t drRoll() override;
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
