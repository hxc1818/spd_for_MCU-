// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Acidic (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   Acidic.java (60 lines)
//
// A corrosive Scorpio variant: every hit and every adjacent counter-attack
// coats the other char in Ooze, and it always drops a Potion of Experience.
//
// PORTED IN FULL: the instance initializer (:34-41), attackProc's Ooze
// (:42-46), defenseProc's adjacent Ooze (:48-54) and createLoot (:56-59).
//
// SEAMS / LIMITATIONS:
//   * Ooze is referenced through Buff::affect<Ooze> and its DURATION, so the
//     volatile kLinkOoze thunk in Acidic.cpp keeps Ooze.cpp.obj (and its
//     SPD_REGISTER_CLASS) in a static-archive link.
//   * Java's single `loot` Object is overwritten from Generator.Category.POTION
//     (inherited from Scorpio) to PotionOfExperience.class; the port keeps
//     typed slots, so lootCategory is reset to reproduce the single value.
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Scorpio.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

class Acidic : public Scorpio {
public:
	Acidic();

	const char* javaClassName() const override;

	// Java: @Override public int attackProc(Char enemy, int damage)
	// (:42-46)
	int32_t attackProc(Char* enemy, int32_t damage) override;

	// Java: @Override public int defenseProc(Char enemy, int damage)
	// (:48-54)
	int32_t defenseProc(Char* enemy, int32_t damage) override;

	// Java: @Override public Item createLoot() (:56-59)
	spd::Ref<items::Item> createLoot() override;
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
