// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.traps.
// GrippingTrap (SPN v4.0.3), implementation. GrippingTrap.h owns the scope and
// the guard notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/GrippingTrap.h"

#include <cstring>

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Bleeding.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Cripple.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Wound.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace traps {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.GrippingTrap";

// The buffs the Java body names: Buff.prolong/affect take the dotted class
// name in the registry-based port.
const char* const kBleeding =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Bleeding";
const char* const kCripple =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Cripple";
const char* const kHazardAssistTracker =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.Trap$"
	"HazardAssistTracker";

// Cripple is named here only as a string (Buff::prolong takes the dotted
// name) and through the compile-time Cripple::DURATION, so this TU would
// otherwise reference no out-of-line Cripple symbol. A static library then
// drops Cripple.cpp.obj and its SPD_REGISTER_CLASS initializer never runs,
// which is exactly the ClassNotFoundException the registry lookup throws.
// This never-called thunk supplies the missing reference: constructing a
// Cripple names Cripple::Cripple(). The volatile read in activate() stops
// the optimiser from discarding it -- [[maybe_unused]] alone, or even
// `(void)kLinkCripple`, is dropped at -O2 (verified with clang -O2).
spd::Ref<actors::buffs::Cripple> (*volatile const kLinkCripple)() = []() {
	return spd::makeRef<actors::buffs::Cripple>();
};

// Java: `c instanceof Mob`. Hero and Mob are the only direct Char
// subclasses in the Java tree and Hero has none, so on a non-null Char this
// is exactly "not a Hero" -- Char::asHero() is the port's hierarchy seam.
bool isMob(actors::Char& ch) {
	return ch.asHero() == nullptr;
}

// Buff::affect/prolong take a Ref<Char> because Char is Ref-owned. A Char
// without a shared owner cannot yield one (shared_from_this would hit
// bad_weak_ptr and terminate), so refuse first -- the Guard.cpp convention.
spd::Ref<actors::Char> refOf(actors::Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"GrippingTrap::activate: %s has no shared owner, so Buff::affect "
			"cannot take a Ref<Char>",
			ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

// Java's instance initializer (:34-40).
GrippingTrap::GrippingTrap() {
	color = GREY;
	shape = DOTS;

	disarmedByActivation = false;
	avoidsClosedSpaces = true;
}

// Java: @Override public void activate() (:42-59)
void GrippingTrap::activate() {
	// Java: Char c = Actor.findChar(pos); (:45)
	actors::Char* const c = actors::Actor::findChar(pos);

	if (c != nullptr && !c->flying) {
		const spd::Ref<actors::Char> target = refOf(*c);

		// Java: if (c instanceof Mob)
		//           Buff.prolong(c, Trap.HazardAssistTracker.class,
		//                        HazardAssistTracker.DURATION); (:48-50)
		if (isMob(*c)) {
			actors::buffs::Buff::prolong<Trap::HazardAssistTracker>(
				target, kHazardAssistTracker,
				Trap::HazardAssistTracker::DURATION);
		}

		// Java: int damage = Math.max(0, (2 + scalingDepth()/2)
		//                                  - c.drRoll()/2); (:51)
		// Integer division on both sides, exactly like Java.
		const int32_t damage = spd::Math::max(
			0, (2 + scalingDepth() / 2) - c->drRoll() / 2);

		// Java: Buff.affect(c, Bleeding.class).set(damage); (:52)
		actors::buffs::Buff::affect<actors::buffs::Bleeding>(target,
		                                                     kBleeding)
			->set(static_cast<float>(damage));

		// Java: Buff.prolong(c, Cripple.class, Cripple.DURATION); (:53)
		actors::buffs::Buff::prolong<actors::buffs::Cripple>(
			target, kCripple, actors::buffs::Cripple::DURATION);

		// Linker anchor, not a call: see kLinkCripple. The volatile load is
		// what keeps Cripple.cpp.obj (and its registration) in the link.
		(void)kLinkCripple;

		// Java: Wound.hit(c); (:54) -- Wound::hit keeps Java's null-sprite
		// guard, so a headless char is a no-op.
		effects::Wound::hit(*c);
	} else {
		// Java: Wound.hit(pos); (:56) -- headless (no hero sprite) it is a
		// no-op inside Wound::hit's own guard.
		effects::Wound::hit(pos);
	}
}

const char* GrippingTrap::javaClassName() const {
	return kName;
}

bool GrippingTrap::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Trap::isInstanceOf(javaClassName);
}

const messages::MessageClass* GrippingTrap::messageClass() const {
	static const messages::MessageClass kChain{kName, Trap::messageClass()};
	return &kChain;
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.GrippingTrap",
	GrippingTrap);

}  // namespace

}  // namespace traps
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
