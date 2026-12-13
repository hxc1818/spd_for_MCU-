// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// CounterBuff (SPN v4.0.3), implementation. See CounterBuff.h for scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/CounterBuff.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.CounterBuff";

// Java: private static final String COUNT = "count" (:43). Private in
// Java, file-local here.
const char* const COUNT = "count";

}  // namespace

// Java (:31-33): count += inc, IEEE float, no rounding anywhere.
void CounterBuff::countUp(float inc) {
	count_ += inc;
}

// Java (:35-37): count -= inc.
void CounterBuff::countDown(float inc) {
	count_ -= inc;
}

// Java (:39-41).
float CounterBuff::count() const {
	return count_;
}

// Java (:45-49): super, then the count -- always, matching Java's
// unconditional put. The float goes through the same bit-exact bundle
// path Actor's "time" uses.
void CounterBuff::storeInBundle(spd::Bundle& bundle) const {
	Buff::storeInBundle(bundle);
	bundle.putFloat(COUNT, count_);
}

// Java (:51-55): super, then an unconditional read; a bundle without the
// key reads 0f, which is also the field default.
void CounterBuff::restoreFromBundle(spd::Bundle& bundle) {
	Buff::restoreFromBundle(bundle);
	count_ = bundle.getFloat(COUNT);
}

const char* CounterBuff::javaClassName() const {
	return kName;
}

// The Buff.h idiom: own name first, then the chain.
bool CounterBuff::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Buff::isInstanceOf(javaClassName);
}

// The Buff.h idiom for the text layer: own binary name first, then the
// parent's chain (CounterBuff -> Buff -> Actor -> Object).
const messages::MessageClass* CounterBuff::messageClass() const {
	static const messages::MessageClass kChain{kName, Buff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.CounterBuff",
	CounterBuff);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
