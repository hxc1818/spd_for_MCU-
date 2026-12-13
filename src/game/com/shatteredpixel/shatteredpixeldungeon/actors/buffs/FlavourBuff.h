// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// FlavourBuff (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/FlavourBuff.java (49 lines), Java's own comment included: "buff
//   whose only internal logic is to wait and detach after a time."
//
// The whole class is the base for the game's duration-labelled buffs
// (Slow, Chill, Speed, Charm, Terror, ...); every member below is one of
// the three Java behaviours:
//   * act() detaches (:29-33) -- the expiry;
//   * desc() formats the turns remaining (:35-38), through the no-arg
//     dispTurns() (:41-43) which feeds visualcooldown() into the base's
//     float overload;
//   * iconTextDisplay() prints the whole turns count for the desktop UI
//     (:45-48).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

class FlavourBuff : public Buff {
public:
	// Java: @Override public boolean act() (:29-33) -- detach + true: the
	// buff is removed from its target and the turn continues.
	bool act() override;

	// Java: @Override public String desc() (:35-38) -- the description
	// with the turns-remaining argument. The argument expression is THIS
	// class's no-arg dispTurns(), not the base's float form.
	spd::String desc() override;

	// Java: @Override public String iconTextDisplay() (:45-48).
	spd::String iconTextDisplay() override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;

protected:
	// Java: protected String dispTurns() (:41-43) -- a NEW overload that
	// forwards to dispTurns(visualcooldown()), NOT an override (the
	// float overload is the base's and stays protected there). C++
	// would hide the base overload for every subclass of THIS class;
	// the using-declaration un-hides it, so the port keeps both forms
	// callable -- this body's own call needs it as much as a future
	// Slow::desc does.
	spd::String dispTurns();
	using Buff::dispTurns;
};

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
