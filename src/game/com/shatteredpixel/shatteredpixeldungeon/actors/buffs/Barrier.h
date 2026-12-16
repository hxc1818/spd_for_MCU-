// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Barrier (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/Barrier.java (112 lines): the generic ShieldBuff.
//     * act() decays the shield by min(1, shield/20) per turn (at least one
//       point every twenty turns), detaching at zero (:51-68);
//     * incShield/setShield reset the partial decay accumulator (:39-49);
//     * the save key "partial_lost_shield" round-trips (:99-111).
//
// HoldFast.buffDecayFactor(target) is unported; if a HoldFast buff is ever
// attached the decay refuses loudly, otherwise the factor is exactly 1.
// fx() needs CharSprite and Blocking.BlockBuff (both unported, guarded).
// tintIcon(Image&) is ported (noosa Image/Visual exist).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/ShieldBuff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

class Barrier : public ShieldBuff {
public:
	Barrier();

	void incShield(int amt) override;
	void setShield(int shield) override;

	bool act() override;

	void fx(bool on) override;
	int32_t icon() override;
	void tintIcon(watabou::noosa::Image& icon) override;
	spd::String iconTextDisplay() override;
	spd::String desc() override;

	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;

private:
	// Java: float partialLostShield; (:37)
	float partialLostShield = 0.0f;
};

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
