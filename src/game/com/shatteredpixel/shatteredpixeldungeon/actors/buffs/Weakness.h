// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Weakness (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/Weakness.java (45 lines): a NEGATIVE, announced FlavourBuff with a
//   20-turn DURATION, BuffIndicator.WEAKNESS and the remaining-time fade.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

class Weakness : public FlavourBuff {
public:
	// Java: public static final float DURATION = 20f; (:28).
	static constexpr float DURATION = 20.0f;

	// Java's instance initializer (:30-33): NEGATIVE + announced.
	Weakness();

	int32_t icon() override;
	float iconFadePercent() override;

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
