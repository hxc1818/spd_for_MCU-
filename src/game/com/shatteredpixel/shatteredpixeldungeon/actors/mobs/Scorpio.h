// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Scorpio (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   Scorpio.java (117 lines)
//
// A demonic ranged mob: it refuses to attack adjacent enemies, keeps its
// distance while hunting, and its projectile can cripple.
//
// PORTED IN FULL: the instance initializer (:41-55), damageRoll (:57-60),
// attackSkill (:62-65), drRoll (:67-70), canAttack's non-adjacent
// PROJECTILE reach (:72-76), attackProc's Cripple proc (:78-86),
// getCloser's kiting retreat (:88-95), aggro's field-of-view gate (:97-105)
// and createLoot (:107-115).
//
// SEAMS / LIMITATIONS (unported dependencies, documented at each site in the
// .cpp):
//   * Light -- Wave 22A delivers actors/buffs/Light.h alongside this wave;
//     viewDistance is Light.DISTANCE (6), exactly Java's field initialiser.
//   * createLoot selects from Generator.Category.POTION's Java class list and
//     instantiates through the class registry: a selected potion that is not
//     ported yet refuses loudly, exactly like Generator's own selection.
//
// C++ SHADOWS, NOT OVERRIDES: Mob::getCloser(int) and Mob::aggro(Char*) are
// non-virtual in the frozen Mob.h, so Scorpio's Java overrides are shadows
// here (the DM201.h note). Direct calls on a Scorpio dispatch here; the Mob
// AI's own calls bind Mob's versions.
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

class Scorpio : public Mob {
public:
	Scorpio();

	const char* javaClassName() const override;

	// Java: @Override public int damageRoll() (:57-60)
	int32_t damageRoll() override;

	// Java: @Override public int attackSkill(Char target) (:62-65)
	int32_t attackSkill(Char* target) override;

	// Java: @Override public int drRoll() (:67-70)
	int32_t drRoll() override;

	// Java: @Override protected boolean canAttack(Char enemy) (:72-76)
	bool canAttack(Char* enemy) override;

	// Java: @Override public int attackProc(Char enemy, int damage)
	// (:78-86)
	int32_t attackProc(Char* enemy, int32_t damage) override;

	// Java: @Override protected boolean getCloser(int target) (:88-95) --
	// C++ SHADOW, NOT AN OVERRIDE (see the header note).
	bool getCloser(int target);

	// Java: @Override public void aggro(Char ch) (:97-105) -- C++ SHADOW,
	// NOT AN OVERRIDE (see the header note).
	void aggro(Char* ch);

	// Java: @Override public Item createLoot() (:107-115)
	spd::Ref<items::Item> createLoot() override;
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
