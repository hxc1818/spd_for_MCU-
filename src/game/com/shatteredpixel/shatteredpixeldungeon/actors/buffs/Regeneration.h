// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Regeneration (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/Regeneration.java (136 lines): the hero's passive HP regeneration.
//     * the initializer (:35-41) makes it act just BEFORE the hero
//       (actPriority = HERO_PRIO - 1), so healing lands before damage;
//     * act() (:46-108) accrues 1/REGENERATION_DELAY of a HP per turn while
//       regen is on, the target is below regencap() and the hero is not
//       starving, then heals whole points and clears `resting` at the cap;
//     * regencap() (:111-113) is the target's HT;
//     * regenOn() (:115-121) is false while a LockedFloor says regen is off;
//     * "partial_regen" round-trips (:123-135).
//
// UNPORTED SEAMS (each documented at its site in Regeneration.cpp):
//   * ChaliceOfBlood.chaliceRegen / SpiritForm.SpiritFormBuff / Artifact: no
//     chalice can exist in this tree, so chaliceLevel stays -1 exactly like
//     Java with no chalice equipped -- the whole factor block is skipped.
//   * SaltCube.healthRegenMultiplier() is exactly 1 without the trinket.
//   * ChaoticCenser.averageTurnsUntilGas() returns -1 (no trinket), so the
//     censer tracker is never attached.
//   * Hero.isStarving() is not ported yet; the port reproduces its body
//     (Buff.affect(this, Hunger).isStarving()) from the Hunger buff in hand.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

class Regeneration : public Buff {
public:
	// Java's instance initializer (:35-41): acts just before the hero.
	Regeneration();

	// Java (:46-108).
	bool act() override;

	// Java (:111-113).
	int32_t regencap();

	// Java (:115-121).
	static bool regenOn();

	// Java: public static final String PARTIAL_REGEN = "partial_regen"; (:123).
	static constexpr const char* PARTIAL_REGEN = "partial_regen";

	// Java (:126-135).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;

private:
	// Java: private float partialRegen = 0f; (:41) and
	// private static final float REGENERATION_DELAY = 10; (:43).
	float partialRegen = 0.0f;
	static constexpr float REGENERATION_DELAY = 10.0f;
};

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
