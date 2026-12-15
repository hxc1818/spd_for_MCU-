// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// GreaterHaste (SPN v4.0.3), implementation. GreaterHaste.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/GreaterHaste.h"

#include <cstring>
#include <string>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.GreaterHaste";

const char* const LEFT = "left";

}  // namespace

// Java's instance initializer (:34-36).
GreaterHaste::GreaterHaste() {
	type = buffType::POSITIVE;
}

// Java (:40-47).
bool GreaterHaste::act() {
	spendMove();
	spend(TICK);
	return true;
}

// Java (:49-54).
void GreaterHaste::spendMove() {
	left--;
	if (left <= 0) {
		detach();
	}
}

// Java (:56-58).
void GreaterHaste::set(int time) {
	left = time;
}

// Java (:60-62): `left += duration` narrows back to int in Java; keep the
// truncation explicit.
void GreaterHaste::extend(float duration) {
	left = spd::Math::toInt(static_cast<float>(left) + duration);
}

// Java (:64-67).
int32_t GreaterHaste::icon() {
	return ui::BuffIndicator::HASTE;
}

// Java (:69-72): icon.hardlight(1f, 0.3f, 0f).
void GreaterHaste::tintIcon(watabou::noosa::Image& icon) {
	icon.hardlight(1.0f, 0.3f, 0.0f);
}

// Java (:74-79): currently tied to the lethal haste talent, as that's the
// only source -- so a null hero is Java's NPE.
float GreaterHaste::iconFadePercent() {
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"GreaterHaste::iconFadePercent: Dungeon.hero is null (Java "
			"NPE'd at hero.pointsInTalent, GreaterHaste.java:77)");
	}
	const float duration = static_cast<float>(
		1 + 2 * Dungeon::hero->pointsInTalent(hero::Talent::LETHAL_HASTE));
	return spd::Math::max(
		0.0f, (duration - static_cast<float>(left)) / duration);
}

// Java (:81-84).
spd::String GreaterHaste::iconTextDisplay() {
	return spd::String(std::to_string(left));
}

// Java (:86-89).
spd::String GreaterHaste::desc() {
	return messages::Messages::get(messageClass(), "desc", left);
}

// Java (:91-103).
void GreaterHaste::storeInBundle(spd::Bundle& bundle) const {
	Buff::storeInBundle(bundle);
	bundle.putInt(LEFT, left);
}

void GreaterHaste::restoreFromBundle(spd::Bundle& bundle) {
	Buff::restoreFromBundle(bundle);
	left = bundle.getInt(LEFT);
}

const char* GreaterHaste::javaClassName() const {
	return kName;
}

bool GreaterHaste::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* GreaterHaste::messageClass() const {
	static const messages::MessageClass kChain{kName, Buff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.GreaterHaste",
	GreaterHaste);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
