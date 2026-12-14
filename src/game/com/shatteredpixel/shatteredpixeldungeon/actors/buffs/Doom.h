// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Doom (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/Doom.java (45 lines): a NEGATIVE, announced Buff with
//   BuffIndicator.CORRUPT and a sprite-only fx().
//
// NOT PORTED: fx(boolean) -- add/remove CharSprite.State.DARKENED. The
//   override refuses loudly when Java would touch the sprite.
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
