// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Drowsy (SPN v4.0.3), implementation. Drowsy.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Drowsy.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/MagicalSleep.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Drowsy";

// Java: target.isImmune(Sleep.class) (:46). The port's immunity entries are
// dotted class names, so the exact Sleep name is the query token.
const char* const kSleep =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Sleep";
const char* const kMagicalSleep =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MagicalSleep";

// Java's `this` for a Char is a GC reference; the port passes the shared
// reference (Burning.cpp's requireCharRef, same shape).
spd::Ref<Char> requireCharRef(Char& ch, const char* where) {
	spd::Ref<Char> ref = ch.weak_from_this().lock();
	if (!ref) {
		spd::throwJavaException(
			"IllegalStateException",
			"%s: unmanaged Char (%s); Buff::affect needs the shared "
			"reference Java's GC always had",
			where, ch.javaClassName());
	}
	return ref;
}

// Linker anchor: act() names MagicalSleep through the affect<T>() template
// only, so a static archive could drop MagicalSleep.cpp and its
// registration. The never-invoked thunk keeps it; the volatile read in act()
// keeps the thunk.
spd::Ref<MagicalSleep> (*volatile const kLinkMagicalSleep)() = []() {
	return spd::makeRef<MagicalSleep>();
};

}  // namespace

// Java's instance initializer (:31-34).
Drowsy::Drowsy() {
	type = buffType::NEUTRAL;
	announced = true;
}

// Java (:37-39).
int32_t Drowsy::icon() {
	return ui::BuffIndicator::DROWSY;
}

// Java (:42-44).
float Drowsy::iconFadePercent() {
	return spd::Math::max(0.0f, (DURATION - visualcooldown()) / DURATION);
}

// Java (:46-51): refused while immune to Sleep.
bool Drowsy::attachTo(Char& target) {
	if (!target.isImmune(Char::DamageSource(kSleep)) &&
	    FlavourBuff::attachTo(target)) {
		return true;
	}
	return false;
}

// Java (:54-59): apply MagicalSleep, then FlavourBuff's own expiry.
bool Drowsy::act() {
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Drowsy::act: target is null (Java NPE'd in Buff.affect, "
			"Drowsy.java:54)");
	}
	(void)kLinkMagicalSleep;
	Buff::affect<MagicalSleep>(requireCharRef(*target, "Drowsy::act"),
	                           kMagicalSleep);
	return FlavourBuff::act();
}

const char* Drowsy::javaClassName() const {
	return kName;
}

bool Drowsy::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Drowsy::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                            FlavourBuff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Drowsy", Drowsy);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
