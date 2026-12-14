// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Chill (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/Chill.java (71 lines): a NEGATIVE FlavourBuff that
//     * detaches Burning on attach (:39-43) -- by Java class name, so it works
//       whether or not Burning's C++ port exists;
//     * exposes speedFactor() (:46-48), the 10%-per-turn slowdown capped at
//       50%, which Char::speed() and the desc() read;
//     * draws BuffIndicator.FROST and overrides desc() with both the turns
//       and the speed reduction percentage (:67-69).
//
// NOT PORTED: fx(boolean)/tintIcon(Image&) -- CharSprite and Image are
//   unported. fx refuses loudly when Java would touch the sprite; there is
//   deliberately no silent visual no-op.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

class Chill : public FlavourBuff {
public:
	// Java: public static final float DURATION = 10f; (:31).
	static constexpr float DURATION = 10.0f;

	// Java's instance initializer (:33-36): NEGATIVE + announced.
	Chill();

	bool attachTo(Char& target) override;
	float speedFactor();

	int32_t icon() override;
	float iconFadePercent() override;
	void fx(bool on) override;
	spd::String desc() override;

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
