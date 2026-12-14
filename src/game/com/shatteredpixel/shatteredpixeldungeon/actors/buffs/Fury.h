// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Fury (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/Fury.java (51 lines): a POSITIVE, announced Buff that stays while
//   the target is at or below LEVEL (50%) of its max HP and detaches above
//   it, spending one TICK per act. BuffIndicator.FURY.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

class Fury : public Buff {
public:
	// Java: public static float LEVEL = 0.5f; (:28) -- NOT final, so not
	// constexpr; defined in Fury.cpp.
	static float LEVEL;

	// Java's instance initializer (:30-33): POSITIVE + announced.
	Fury();

	bool act() override;
	int32_t icon() override;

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
