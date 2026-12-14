// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Recharging (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/Recharging.java (59 lines): a POSITIVE FlavourBuff with a 30-turn
//   DURATION, BuffIndicator.RECHARGING, the remaining-time fade, and
//   remainder() (:55-57) -- min(1, cooldown()), the partial-turn charge the
//   wand/staff recharge code reads.
//
// NOT PORTED: tintIcon(Image&) -- com.watabou.noosa.Image is unported, so
//   Java's icon.hardlight(1, 1, 0) refuses loudly.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

class Recharging : public FlavourBuff {
public:
	// Java: public static final float DURATION = 30f; (:29).
	static constexpr float DURATION = 30.0f;

	// Java's instance initializer (:31-33): POSITIVE only.
	Recharging();

	int32_t icon() override;
	void tintIcon(watabou::noosa::Image& icon) override;
	float iconFadePercent() override;

	// Java (:55-57): Math.min(1f, cooldown()) -- the fraction of a turn this
	// buff still has, so a charger acting after it sees the real remainder.
	float remainder();

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
