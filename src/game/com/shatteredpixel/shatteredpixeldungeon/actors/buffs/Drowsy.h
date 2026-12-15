// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Drowsy (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/Drowsy.java (60 lines): the short NEUTRAL, announced FlavourBuff
//   that turns into MagicalSleep.
//     * DURATION = 5f (:29);
//     * attachTo() (:46-51) refuses when the target is immune to Sleep;
//     * act() (:54-59) applies MagicalSleep, then runs FlavourBuff's expiry;
//     * icon is BuffIndicator.DROWSY (:37-39) with the remaining-time fade
//       (:42-44).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

class Drowsy : public FlavourBuff {
public:
	// Java: public static final float DURATION = 5f; (:29).
	static constexpr float DURATION = 5.0f;

	// Java's instance initializer (:31-34): NEUTRAL + announced.
	Drowsy();

	int32_t icon() override;
	float iconFadePercent() override;

	// Java (:46-51).
	bool attachTo(Char& target) override;

	// Java (:53-59).
	bool act() override;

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
