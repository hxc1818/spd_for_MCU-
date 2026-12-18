// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Doom (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/Doom.java (45 lines): a NEGATIVE, announced Buff with
//   BuffIndicator.CORRUPT and the DARKENED sprite fx().
//
// The damage amplification (+67%) is not this class's: Char::damage applies
// it when it finds the attached Doom, exactly like Char.java:849-853. The
// sprite fx() is real against the ported CharSprite (State::DARKENED is a
// DarkBlock); with the headless null sprite it is a no-op, the port policy.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

class Doom : public Buff {
public:
	// Java's instance initializer (:29-32): NEGATIVE + announced.
	Doom();

	void fx(bool on) override;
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
