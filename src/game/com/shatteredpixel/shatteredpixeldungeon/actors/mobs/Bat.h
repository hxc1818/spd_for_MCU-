// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Bat (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   Bat.java (96 lines)
//
// A flying, double-speed melee mob. Its attack heals it for the part of the
// hit above 4 damage, capped at max HP, and it drops a PotionOfHealing from
// the BAT_HP limited drop (the drop chance shrinks as that counter grows).
//
// GUARDED (unported dependencies, documented at each site in the .cpp):
//   * BatSprite / CharSprite.showStatusWithIcon (:79) -- the sprite package is
//     unported. Every visual site is behind `sprite == nullptr` (the only
//     representable state) and refuses loudly if a sprite ever exists.
//   * PotionOfHealing loot (:47) -- the item IS ported in this tree
//     (items/potions/generated_potions), so loot keeps Java's dotted Class
//     form; createLoot() then reaches Mob::createLoot()'s documented
//     exotic-potion refusal, exactly like Swarm.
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

class Bat : public Mob {
public:
	Bat();

	const char* javaClassName() const override;

	// Java: @Override public int damageRoll() (:52-54)
	int32_t damageRoll() override;

	// Java: @Override public int attackSkill(Char target) (:57-59)
	int32_t attackSkill(Char* target) override;

	// Java: @Override public int drRoll() (:62-64)
	int32_t drRoll() override;

	// Java: @Override public void die(Object cause) (:67-70). The cause
	// parameter is gone with Char's (Char.h).
	void die() override;

	// Java: @Override public int attackProc(Char enemy, int damage) (:73-83).
	// Heals min(damage - 4, HT - HP) when that is positive; the floating-text
	// status is sprite-only and guarded.
	int32_t attackProc(Char* enemy, int32_t damage) override;

	// Java: @Override public float lootChance() (:86-88)
	float lootChance() override;

	// Java: @Override public Item createLoot() (:91-94)
	spd::Ref<items::Item> createLoot() override;
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
