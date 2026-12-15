// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Slime (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   Slime.java (84 lines)
//
// A small melee mob whose damage() is curved by the Ascension challenge and
// whose loot is a tier-2 melee weapon from a limited drop. The Ascension
// modifier is unported: the modifier-1 path is ported exactly and a hero
// carrying AscensionChallenge refuses; see Slime.cpp.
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

class Slime : public Mob {
public:
	Slime();

	const char* javaClassName() const override;

	// Java: @Override public int damageRoll() (:47-50)
	int32_t damageRoll() override;

	// Java: @Override public int attackSkill(Char target) (:52-55)
	int32_t attackSkill(Char* target) override;

	// Java: @Override public void damage(int dmg, Object src) (:57-67).
	// The AscensionChallenge prelude is unported; see Slime.cpp.
	void damage(int32_t dmg, const Char::DamageSource& src) override;

	// Java: @Override public float lootChance() (:69-74)
	float lootChance() override;

	// Java: @Override public Item createLoot() (:76-83)
	spd::Ref<items::Item> createLoot() override;
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
