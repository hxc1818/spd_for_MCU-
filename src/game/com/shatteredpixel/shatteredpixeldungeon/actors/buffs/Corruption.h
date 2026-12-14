// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Corruption (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/Corruption.java (105 lines): a NEGATIVE, announced AllyBuff and
//   DOTbuff.
//     * corruptionHeal() tops the target up to HT and detaches every NEGATIVE
//       buff except SoulMark (:38-47);
//     * act() accrues HT/100 per turn, damaging for the whole part each tick
//       (:58-68);
//     * totalIncomingDMG() is the target's whole HT (:88-91);
//     * the save key "partial_damage" keeps Java's asymmetry: stored as a
//       float, restored with getInt (:93-104).
//
// fx() touches CharSprite only and refuses when a sprite exists.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/AllyBuff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

class Corruption : public AllyBuff, public Buff::DOTbuff {
public:
	Corruption();

	// Java: public static void corruptionHeal(Char target) (:38-47)
	static void corruptionHeal(Char& target);

	bool attachTo(Char& target) override;
	bool act() override;
	void fx(bool on) override;
	int32_t icon() override;

	int32_t totalIncomingDMG() override;
	Buff::DOTbuff* asDOTbuff() override { return this; }

	// Java: public static final String PARTIAL_DAMAGE = "partial_damage";
	static constexpr const char* PARTIAL_DAMAGE = "partial_damage";

	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;

private:
	// Java: private float partialDamage = 0f; (:34)
	float partialDamage = 0.0f;
};

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
