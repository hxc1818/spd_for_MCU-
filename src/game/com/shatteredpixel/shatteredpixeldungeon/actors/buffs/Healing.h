// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Healing (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/Healing.java (146 lines): a POSITIVE healing-over-time buff that
//   acts just before the hero (actPriority = HERO_PRIO - 1, :40-45).
//     * act() heals a gated amount per tick, clears the hero's `resting` flag
//       at full HP or expiry, and detaches when the pool is empty (:52-77);
//     * setHeal() combines several sources by taking the best of each
//       property (pool, percent, flat, :98-115);
//     * the save keys are Java's, including the pre-v4.0 "vial_level" read.
//
// VialOfBlood (the trinket) is unported: setHeal(..., applyVialEffect=true)
// refuses loudly, and with no vial limiting level healingThisTick() is
// exactly Java's gated formula.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

class Healing : public Buff {
public:
	Healing();

	bool act() override;

	void setHeal(int amount, float percentPerTick, int flatPerTick);
	void setHeal(int amount, float percentPerTick, int flatPerTick,
	             bool applyVialEffect);
	void increaseHeal(int amount);

	void fx(bool on) override;

	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	int32_t icon() override;
	spd::String iconTextDisplay() override;
	spd::String desc() override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;

private:
	// Java: private int healingLeft; (:35) / private float
	// percentHealPerTick; (:37) / private int flatHealPerTick; (:38) /
	// private int bloodVialLimitingLevel = -1; (:40)
	int healingLeft = 0;
	float percentHealPerTick = 0.0f;
	int flatHealPerTick = 0;
	int bloodVialLimitingLevel = -1;

	// Java: private int healingThisTick() (:79-89)
	int healingThisTick();
};

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
