// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// PhysicalEmpower (SPN v4.0.3), implementation. The header owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/PhysicalEmpower.h"

#include <cstdint>
#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.PhysicalEmpower";

// Java: private static final String BOOST = "boost"; LEFT = "left"; (:73-74).
const char* const BOOST = "boost";
const char* const LEFT = "left";

// Java's Talent.STRENGTHENING_MEAL, read through Hero::pointsInTalent.
const char* const kStrengtheningMeal = "STRENGTHENING_MEAL";

// Java int multiplication wraps on overflow; signed C++ overflow is UB.
// This is the exact two's-complement product Java computes.
int32_t javaIntMul(int32_t a, int32_t b) {
	return static_cast<int32_t>(static_cast<uint32_t>(a) *
	                            static_cast<uint32_t>(b));
}

}  // namespace

// Java's instance initializer (:33-35).
PhysicalEmpower::PhysicalEmpower() {
	type = buffType::POSITIVE;
}

// Java (:66-71).
void PhysicalEmpower::set(int32_t dmg, int32_t hits) {
	if (javaIntMul(dmg, hits) > javaIntMul(dmgBoost, left)) {
		dmgBoost = dmg;
		left = hits;
	}
}

// Java (:37-40).
int32_t PhysicalEmpower::icon() {
	return ui::BuffIndicator::UPGRADE;
}

// Java (:42-45): icon.hardlight(1, 0.5f, 0). Image is unported.
void PhysicalEmpower::tintIcon(watabou::noosa::Image& icon) {
	(void)icon;
	spd::throwJavaException(
		"UnsupportedOperationException",
		"PhysicalEmpower::tintIcon: com.watabou.noosa.Image is not ported "
		"(Java: icon.hardlight(1, 0.5f, 0), PhysicalEmpower.java:44)");
}

// Java (:47-51), with the no-hero reduction documented in the header.
float PhysicalEmpower::iconFadePercent() {
	const int32_t points =
		Dungeon::hero ? Dungeon::hero->pointsInTalent(kStrengtheningMeal) : 0;
	const int32_t maxInt = 1 + points;
	const float max = static_cast<float>(maxInt);
	return Math::max(0.0f, (max - static_cast<float>(left)) / max);
}

// Java (:53-56).
spd::String PhysicalEmpower::iconTextDisplay() {
	return spd::String(std::to_string(left));
}

// Java (:58-61).
spd::String PhysicalEmpower::desc() {
	return messages::Messages::get(messageClass(), "desc", dmgBoost, left);
}

// Java (:76-81).
void PhysicalEmpower::storeInBundle(spd::Bundle& bundle) const {
	Buff::storeInBundle(bundle);
	bundle.putInt(BOOST, dmgBoost);
	bundle.putInt(LEFT, left);
}

// Java (:83-88).
void PhysicalEmpower::restoreFromBundle(spd::Bundle& bundle) {
	Buff::restoreFromBundle(bundle);
	dmgBoost = bundle.getInt(BOOST);
	left = bundle.getInt(LEFT);
}

const char* PhysicalEmpower::javaClassName() const {
	return kName;
}

bool PhysicalEmpower::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* PhysicalEmpower::messageClass() const {
	static const messages::MessageClass kChain{kName, Buff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.PhysicalEmpower",
	PhysicalEmpower);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
