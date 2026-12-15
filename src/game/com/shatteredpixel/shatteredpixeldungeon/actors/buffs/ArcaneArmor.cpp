// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// ArcaneArmor (SPN v4.0.3), implementation. ArcaneArmor.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/ArcaneArmor.h"

#include <cstring>
#include <string>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/watabou/noosa/Image.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.ArcaneArmor";
const char* const kHero =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero";

const char* const LEVEL = "level";
const char* const INTERVAL = "interval";

bool isHero(const Char& ch) {
	return std::strcmp(ch.javaClassName(), kHero) == 0;
}

}  // namespace

// Java's instance initializer (:33-35).
ArcaneArmor::ArcaneArmor() {
	type = buffType::POSITIVE;
}

// Java (:40-56): tick once per interval, drop a level, detach at zero (or
// immediately when the target is dead).
bool ArcaneArmor::act() {
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ArcaneArmor::act: target is null (Java NPE'd at "
			"target.isAlive, ArcaneArmor.java:42)");
	}
	if (target->isAlive()) {
		spend(static_cast<float>(interval));
		if (--level_ <= 0) {
			detach();
		}
	} else {
		detach();
	}
	return true;
}

// Java (:58-60).
int32_t ArcaneArmor::level() const {
	return level_;
}

// Java (:62-69): prefer the combination with the larger
// sqrt(interval)*level (double arithmetic in Java, since Math.sqrt takes a
// double), then rewind the schedule so the new interval starts now.
void ArcaneArmor::set(int value, int time) {
	if (spd::Math::sqrt(static_cast<double>(interval)) *
	        static_cast<double>(level_) <
	    spd::Math::sqrt(static_cast<double>(time)) *
	        static_cast<double>(value)) {
		level_ = value;
		interval = time;
		spend(static_cast<float>(time) - cooldown() - 1.0f);
	}
}

// Java (:71-73).
void ArcaneArmor::delay(float value) {
	spend(value);
}

// Java (:75-78): shares BuffIndicator.ARMOR with Barrier/Berserk/...
int32_t ArcaneArmor::icon() {
	return ui::BuffIndicator::ARMOR;
}

// Java (:80-83): icon.hardlight(1f, 0.5f, 2f). noosa Image is ported, so the
// tint is real.
void ArcaneArmor::tintIcon(watabou::noosa::Image& icon) {
	icon.hardlight(1.0f, 0.5f, 2.0f);
}

// Java (:85-92): with a Hero the cap is lvl/2 + 5 (int arithmetic), else 0.
float ArcaneArmor::iconFadePercent() {
	if (target != nullptr && isHero(*target)) {
		const hero::Hero& heroChar = static_cast<const hero::Hero&>(*target);
		const float max = static_cast<float>(heroChar.lvl / 2 + 5);
		return (max - static_cast<float>(level_)) / max;
	}
	return 0.0f;
}

// Java (:94-97): Integer.toString(level).
spd::String ArcaneArmor::iconTextDisplay() {
	return spd::String(std::to_string(level_));
}

// Java (:99-102).
spd::String ArcaneArmor::desc() {
	return messages::Messages::get(messageClass(), "desc", level_,
	                               dispTurns(visualcooldown()));
}

// Java (:104-119).
void ArcaneArmor::storeInBundle(spd::Bundle& bundle) const {
	Buff::storeInBundle(bundle);
	bundle.putInt(INTERVAL, interval);
	bundle.putInt(LEVEL, level_);
}

void ArcaneArmor::restoreFromBundle(spd::Bundle& bundle) {
	Buff::restoreFromBundle(bundle);
	interval = bundle.getInt(INTERVAL);
	level_ = bundle.getInt(LEVEL);
}

const char* ArcaneArmor::javaClassName() const {
	return kName;
}

bool ArcaneArmor::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* ArcaneArmor::messageClass() const {
	static const messages::MessageClass kChain{kName, Buff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.ArcaneArmor",
	ArcaneArmor);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
