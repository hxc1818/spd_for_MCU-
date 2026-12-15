// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.traps.
// AlarmTrap (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/traps/
//   AlarmTrap.java (54 lines)
//
// PORTED:
//   * the instance initializer (:35-38): color = RED, shape = DOTS;
//   * activate()'s real gameplay effect (:43-45): every Mob on the level is
//     beckoned to the trap's cell. Mob::beckon() is ported, so the state
//     change (state -> WANDERING unless hunting/fleeing, target = cell) is
//     real;
//   * name()/desc() through Trap's Messages lookup: messageClass() links this
//     class onto Trap's chain, so levels.traps.alarmtrap.{name,desc} resolve.
//
// GUARDED (unported dependencies):
//   * activate()'s heroFOV branch (:47-50): GLog.w(Messages.get(this,
//     "alarm")) and CellEmitter.center(pos).start(Speck.factory(SCREAM),
//     0.3f, 3). GLog is the UI log and the effects package is unported; when
//     the hero can see the trap the branch refuses loudly instead of
//     silently losing the alarm feedback.
//   * Sample.INSTANCE.play(Assets.Sounds.ALERT) (:52) is audio only -- a
//     documented no-op, exactly like Trap::trigger's TRAP sound.
//
// The class registers itself by hand in AlarmTrap.cpp, so the generated save
// registry drops its stub.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/Trap.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace traps {

class AlarmTrap : public Trap {
public:
	// Java's instance initializer (:35-38).
	AlarmTrap();

	// Java: @Override public void activate() (:40-53).
	void activate() override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

}  // namespace traps
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
