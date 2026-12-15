// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// abilities.rogue.SmokeBomb (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/hero/
//   abilities/rogue/SmokeBomb.java (235 lines)
//
// WHAT THIS IS: the Rogue's Smoke Bomb armor ability and its nested
// SmokeBomb$NinjaLog NPC.
//
// STRUCTURE (Talent.h's precedent): NinjaLog is a top-level C++ class named
// by its Java simple name; its save name stays "...rogue.SmokeBomb$NinjaLog".
// NinjaLog extends NPC, which IS ported.
//
// PORTED IN FULL:
//   * the constructor (baseChargeUse = 50), targetingPrompt(),
//     useTargeting() == false, chargeUse() (the Shadow Step discount while
//     invisible), talents() and the Messages seams;
//   * activate()'s guards (rooted, the 6-tile PathFinder flood, FOV and
//     occupied-target checks), the adjacent-mob blindness/wander loop, the
//     Body Replacement decoy replacement, the Hasty Retreat Haste +
//     Invisibility, ScrollOfTeleportation.appear, occupyCell and the
//     spend/next split;
//   * NinjaLog: defenseSkill 0, INORGANIC, ALLY, HT/HP 20 scaled by Body
//     Replacement, drRoll(), and the Dread/Terror/Amok/Charm/Sleep/AllyBuff
//     immunities.
//
// LOUD STUBS / SKIPPED:
//   * armor.charge/updateQuickslot -- ClassArmor is unported; the refusal is
//     deferred to the end of activate().
//   * Dungeon.observe() is a loud stub in this build; GameScene.updateFog()
//     after it is rendering-only and skipped.
//   * sprite/particle/audio work (hero.sprite, CellEmitter, Sample,
//     NinjaLogSprite) is skipped: CharSprite is unported and the only
//     representable sprite state is null.
//   * GameScene.add(NinjaLog) is done as its scheduler half (level.mobs +
//     Actor.add); the sprite half refuses only when a GameScene exists.
#pragma once

#include <cstdint>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/ArmorAbility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/NPC.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {
namespace abilities {
namespace rogue {

// Java: public static class NinjaLog extends NPC (SmokeBomb.java:165-199).
class NinjaLog : public mobs::npcs::NPC {
public:
	// Java's instance initializers (:167-178 and :190-197).
	NinjaLog();

	// Java (:180-188).
	int32_t drRoll() override;

	const char* javaClassName() const override;
};

// Java: public class SmokeBomb extends ArmorAbility (SmokeBomb.java:60).
class SmokeBomb : public ArmorAbility {
public:
	// Java's instance initializer: { baseChargeUse = 50; } (:62-64).
	SmokeBomb();

	// Java (:66-69).
	spd::String targetingPrompt() override;

	// Java (:71-74). NOT an override: the frozen ArmorAbility.h declares
	// useTargeting() non-virtual, so this is a C++ shadow (the
	// MagesStaff::buffedVisiblyUpgraded situation) -- a call through
	// ArmorAbility& still binds the base's implementation.
	bool useTargeting();

	// Java (:76-84).
	float chargeUse(Hero& hero) override;

	// Java (:160-163).
	std::vector<Talent> talents() override;

	const char* javaClassName() const override;
	const messages::MessageClass* messageClass() const override;

protected:
	// Java (:86-153). See the header note.
	void activate(items::armor::ClassArmor& armor, Hero& hero,
	              int32_t target) override;
};

}  // namespace rogue
}  // namespace abilities
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
