// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Foresight (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/Foresight.java (63 lines): a POSITIVE FlavourBuff with a 400-turn
//   DURATION and a reveal DISTANCE of 8. Attaching to the hero clears the
//   hero's mapped flag and re-runs Hero::search() so the VFX sweep starts.
//
// Hero::search() is itself a loud stub in this build (Hero.h), so attaching
// to a real hero refuses there; the Level flag write is real and tested.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

class Foresight : public FlavourBuff {
public:
	// Java: public static final float DURATION = 400f; (:30)
	//       public static final int DISTANCE = 8; (:32).
	static constexpr float DURATION = 400.0f;
	static constexpr int32_t DISTANCE = 8;

	// Java's instance initializer (:34-37): POSITIVE only.
	Foresight();

	bool attachTo(Char& target) override;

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
