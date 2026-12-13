// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// CounterBuff (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/CounterBuff.java (56 lines), Java's own comment included: "A buff
//   whose only purposes is to keep track of a count of some form."
//
// This is the class behind Buff::count()'s family (Buff.java:197-201): a
// counter that lives on the char, accumulates float increments, and saves
// itself as one float. Every game subclass (Combo counters, Corruption
// stacks, talent trackers) only adds its own expiry logic on top.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

class CounterBuff : public Buff {
public:
	// Java: public void countUp(float) (:31-33) / countDown(float)
	// (:35-37) -- plain IEEE accumulate/decrement, no rounding, so the
	// counter is bit-exact across save round-trips. count() (:39-41) is
	// the read.
	void countUp(float inc);
	void countDown(float inc);
	float count() const;

	// Bundlable (:43-55): the count is written UNCONDITIONALLY (:48 --
	// Java's put always fires, even for 0f) and read back
	// unconditionally (:54), which Java's opt-style getFloat makes
	// equal to a missing key. A CounterBuff saved by Java always has the
	// key; the port's saves match.
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;

private:
	// Java: private float count = 0 (:29). Trailing underscore: Java also
	// names a method count() and C++ cannot carry both spellings.
	// Private exactly like Java's -- subclasses go through countUp/
	// countDown, and the save code reads the field directly, here too.
	float count_ = 0.0f;
};

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
