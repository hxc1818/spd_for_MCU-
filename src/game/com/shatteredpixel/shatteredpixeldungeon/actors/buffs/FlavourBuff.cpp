// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// FlavourBuff (SPN v4.0.3), implementation. See FlavourBuff.h for scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"

#include <cstring>

#include "compat/java_math.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.FlavourBuff";

}  // namespace

// Java (:29-33): expire -- detach() and report the turn can continue.
bool FlavourBuff::act() {
	detach();
	return true;
}

// Java (:35-38): Messages.get(this, "desc", dispTurns()). The args form
// substitutes the formatted turns into the translation's %s; the lookup
// walks this class's MessageClass chain (FlavourBuff.cpp).
spd::String FlavourBuff::desc() {
	return messages::Messages::get(messageClass(), "desc", dispTurns());
}

// Java (:41-43): dispTurns(visualcooldown()) -- unqualified lookup finds
// the base's protected float overload through the header's
// using-declaration, and virtual dispatch inside dispTurns(float) is
// moot (no subclass of FlavourBuff overrides it in the Java corpus).
spd::String FlavourBuff::dispTurns() {
	return dispTurns(visualcooldown());
}

// Java (:45-48): Integer.toString((int)visualcooldown()).
//   * the (int) cast is Java's SATURATING float->int narrowing; a plain
//     C++ cast is UB out of int range, and a diactivated flavour buff's
//     cooldown()+1f IS out of range (FLT_MAX+1f), so the conversion is
//     Math::toInt -- Java saturates to Integer.MAX_VALUE there;
//   * Integer::toString is declared in compat/java_math.h but defined
//     nowhere in this tree (dangling compat declaration; the format
//     worker owns it), so the digits come from std::to_string -- the
//     same decimal output for every in-range int (Statistics.cpp:139
//     set the precedent).
spd::String FlavourBuff::iconTextDisplay() {
	return spd::String(
		std::to_string(spd::Math::toInt(visualcooldown())));
}

const char* FlavourBuff::javaClassName() const {
	return kName;
}

// The Buff.h idiom: own name first, then the chain. A FlavourBuff answers
// yes for FlavourBuff AND for Buff -- Java's isInstance over the same
// hierarchy.
bool FlavourBuff::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Buff::isInstanceOf(javaClassName);
}

// The Buff.h idiom for the text layer: own binary name first, then the
// parent's chain (FlavourBuff -> Buff -> Actor -> Object).
const messages::MessageClass* FlavourBuff::messageClass() const {
	static const messages::MessageClass kChain{kName, Buff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.FlavourBuff",
	FlavourBuff);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
