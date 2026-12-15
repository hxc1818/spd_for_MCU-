// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// TimeStasis (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/TimeStasis.java (83 lines): the "frozen in time" buff the Cursed
//   Wand and the Timekeeper's Hourglass put on a char.
//     * the initializer (:31-34): POSITIVE, and actPriority = BUFF_PRIO - 3
//       so it acts after every other buff;
//     * attachTo() (:37-54) counts invisible+ and paralysed+, and calls
//       next();
//     * spend() (:56-65, see the header note on why it is a C++ shadow)
//       tops up Hunger with the cooldown just spent, never while starving;
//     * detach() (:67-73) releases both counters and refreshes vision;
//     * fx() (:75-81) is the CharSprite paralysed/invisible state.
//
// Dungeon.observe() is a loud stub in this build; CharSprite is unported and
// fx() follows the MagicalSleep rule (null sprite nothing, real sprite
// refuses).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

class TimeStasis : public FlavourBuff {
public:
	// Java's instance initializer (:31-34).
	TimeStasis();

	// Java (:37-54).
	bool attachTo(Char& target) override;

	// Java: @Override protected void spend(float time) (:56-65).
	//
	// C++ SHADOW, NOT AN OVERRIDE: the frozen Actor.h declares spend() as a
	// plain non-virtual member, exactly like Monk::spend (Monk.h:69-72).
	// Public here because Buff::affect<T>(target, name, duration) is the
	// Java call site that dispatches to it, and it must stay callable from
	// that base-class scope.
	void spend(float time);

	// Java (:67-73).
	void detach() override;

	// Java (:75-81).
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
