// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Sleep (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/Sleep.java (34 lines): the bare FlavourBuff marker plus SWS (the
//   stealth multiplier sleeping mobs use) and a sprite-only fx().
//
// NOT PORTED: fx(boolean) -- it calls target.sprite.idle(), and CharSprite
//   is unported. The override refuses loudly whenever Java would touch the
//   sprite (i.e. on fx(true)).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

class Sleep : public FlavourBuff {
public:
	// Java: public static final float SWS = 1.5f; (:31).
	static constexpr float SWS = 1.5f;

	void fx(bool on) override;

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
