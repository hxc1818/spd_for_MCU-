// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Chill (SPN v4.0.3), implementation. Chill.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Chill.h"

#include <cstring>

#include "compat/java_math.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Chill";

// Java: Buff.detach(target, Burning.class) (:40). A dotted name, so the
// detach walks any attached buff assignable to Burning without this file
// needing Burning's port.
const char* const kBurning =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Burning";

}  // namespace

// Java's instance initializer (:33-36).
Chill::Chill() {
	type = buffType::NEGATIVE;
	announced = true;
}

// Java (:39-43): detach Burning FIRST, then the normal attach (so an immune
// target still loses its burning). The static detach takes the Ref Java's GC
// handed it; Char is Ref-owned by contract (Char.h), and an unmanaged Char is
// outside that contract -- refused loudly rather than handing out a bad Ref.
bool Chill::attachTo(Char& target) {
	const spd::Ref<Char> targetRef = target.weak_from_this().lock();
	if (!targetRef) {
		spd::throwJavaException(
			"IllegalStateException",
			"Chill::attachTo on an unmanaged Char (%s): Buff::detach needs "
			"the shared reference Java's GC always had (Chill.java:40)",
			target.javaClassName());
	}
	Buff::detach(targetRef, kBurning);
	return FlavourBuff::attachTo(target);
}

// Java (:46-48): every remaining turn cuts 10%, floored at 50%.
float Chill::speedFactor() {
	return Math::max(0.5f, 1.0f - cooldown() * 0.1f);
}

// Java (:51-53).
int32_t Chill::icon() {
	return ui::BuffIndicator::FROST;
}

// Java (:56-58).
float Chill::iconFadePercent() {
	return Math::max(0.0f, (DURATION - visualcooldown()) / DURATION);
}

// Java (:61-64): add/remove CharSprite.State.CHILLED. CharSprite is
// unported, so a real sprite call has nowhere to go; refusing is loud.
void Chill::fx(bool on) {
	if (target != nullptr && target->sprite != nullptr) {
		spd::throwJavaException(
			"UnsupportedOperationException",
			"Chill::fx(%s): com.shatteredpixel.shatteredpixeldungeon.sprites."
			"CharSprite is not ported (Java: sprite.%s(State.CHILLED), "
			"Chill.java:62-63)",
			on ? "true" : "false", on ? "add" : "remove");
	}
}

// Java (:67-69): the turns plus the speed reduction, both formatted.
spd::String Chill::desc() {
	return messages::Messages::get(
		messageClass(), "desc", dispTurns(),
		messages::Messages::decimalFormat("#.##", (1.0f - speedFactor()) * 100.0f));
}

const char* Chill::javaClassName() const {
	return kName;
}

bool Chill::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Chill::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                            FlavourBuff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Chill", Chill);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
