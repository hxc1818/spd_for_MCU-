// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Barkskin (SPN v4.0.3), implementation. Barkskin.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Barkskin.h"

#include <cstring>
#include <string>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Barkskin";
const char* const kHero =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero";

const char* const LEVEL = "level";
const char* const INTERVAL = "interval";

// BuffIndicator.BARKSKIN = 24 (BuffIndicator.java:77). The constant is not in
// ui/BuffIndicator.h yet -- that header belongs to the sibling worker this
// wave -- so it stays file-local here.
constexpr int32_t kBarkskin = 24;  // BuffIndicator::BARKSKIN

bool isHero(const Char& ch) {
	return std::strcmp(ch.javaClassName(), kHero) == 0;
}

}  // namespace

// Java's instance initializer (:33-35).
Barkskin::Barkskin() {
	type = buffType::POSITIVE;
}

// Java (:40-56).
bool Barkskin::act() {
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Barkskin::act: target is null (Java NPE'd at target.isAlive, "
			"Barkskin.java:42)");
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
int32_t Barkskin::level() const {
	return level_;
}

// Java (:62-68): keep the stronger level, then start the new interval now.
void Barkskin::set(int value, int time) {
	if (level_ <= value) {
		level_ = value;
		interval = time;
		spend(static_cast<float>(time) - cooldown() - 1.0f);
	}
}

// Java (:70-72).
void Barkskin::delay(float value) {
	spend(value);
}

// Java (:74-77).
int32_t Barkskin::icon() {
	return kBarkskin;
}

// Java (:79-87): max(lvl*pointsInTalent(BARKSKIN)/2, 2+lvl/3), int math.
float Barkskin::iconFadePercent() {
	if (target != nullptr && isHero(*target)) {
		hero::Hero& heroChar = static_cast<hero::Hero&>(*target);
		float max = static_cast<float>(
			heroChar.lvl *
			heroChar.pointsInTalent(hero::Talent::BARKSKIN) / 2);
		max = spd::Math::max(max, static_cast<float>(2 + heroChar.lvl / 3));
		return spd::Math::max(
			0.0f, (max - static_cast<float>(level_)) / max);
	}
	return 0.0f;
}

// Java (:89-92).
spd::String Barkskin::iconTextDisplay() {
	return spd::String(std::to_string(level_));
}

// Java (:94-97).
spd::String Barkskin::desc() {
	return messages::Messages::get(messageClass(), "desc", level_,
	                               dispTurns(visualcooldown()));
}

// Java (:99-114).
void Barkskin::storeInBundle(spd::Bundle& bundle) const {
	Buff::storeInBundle(bundle);
	bundle.putInt(INTERVAL, interval);
	bundle.putInt(LEVEL, level_);
}

void Barkskin::restoreFromBundle(spd::Bundle& bundle) {
	Buff::restoreFromBundle(bundle);
	interval = bundle.getInt(INTERVAL);
	level_ = bundle.getInt(LEVEL);
}

// Java (:119-125).
int32_t Barkskin::currentLevel(Char& ch) {
	int32_t result = 0;
	for (const spd::Ref<Buff>& b : ch.buffs(kName)) {
		const Barkskin* const skin = static_cast<Barkskin*>(b.get());
		result = spd::Math::max(result, skin->level_);
	}
	return result;
}

// Java (:128-136): buffs(name) is a copy, so set() during the walk is safe
// exactly like Java's fresh ArrayList.
void Barkskin::conditionallyAppend(Char& ch, int level, int interval) {
	for (const spd::Ref<Buff>& b : ch.buffs(kName)) {
		Barkskin* const skin = static_cast<Barkskin*>(b.get());
		if (skin->interval == interval) {
			skin->set(level, interval);
			return;
		}
	}
	const spd::Ref<Char> targetRef = ch.weak_from_this().lock();
	if (!targetRef) {
		spd::throwJavaException(
			"IllegalStateException",
			"Barkskin::conditionallyAppend on an unmanaged Char (%s): "
			"Buff::append needs the shared reference Java's GC always had "
			"(Barkskin.java:135)",
			ch.javaClassName());
	}
	Buff::append<Barkskin>(targetRef, kName)->set(level, interval);
}

const char* Barkskin::javaClassName() const {
	return kName;
}

bool Barkskin::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Barkskin::messageClass() const {
	static const messages::MessageClass kChain{kName, Buff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Barkskin",
	Barkskin);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
