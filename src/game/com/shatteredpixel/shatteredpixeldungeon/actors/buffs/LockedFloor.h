// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// LockedFloor (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/LockedFloor.java (80 lines): the boss-floor lock timer. `left`
//   starts at 50 turns (20 with the STRONGER_BOSSES challenge), ticks down one
//   per act, and regenOn() is true while any is left. The buff detaches as
//   soon as Dungeon.level is no longer locked.
//
// The Level dereference is guarded: Java NPEs on a null Dungeon.level, the
// port refuses loudly instead of touching a null Ref (Level.h's policy).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

class LockedFloor : public Buff {
public:
	LockedFloor();

	bool act() override;

	// Java (:48-55).
	void addTime(float time);
	void removeTime(float time);

	// Java (:57-59): passive beneficial effects are on while left >= 1.
	bool regenOn();

	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	int32_t icon() override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;

private:
	// Java: private float left = Dungeon.isChallenged(STRONGER_BOSSES) ? 20 : 50;
	// (:33). The initializer is moved into the constructor because Dungeon.h
	// is not visible in the header.
	float left = 0.0f;
};

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
