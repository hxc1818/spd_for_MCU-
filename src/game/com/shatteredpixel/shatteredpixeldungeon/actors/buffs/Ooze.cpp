// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Ooze (SPN v4.0.3), implementation. Ooze.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Ooze.h"

#include <cmath>
#include <cstring>
#include <string>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Ooze";
const char* const LEFT = "left";
const char* const ACTED = "acted";

}  // namespace

// Java's instance initializer (:39-42).
Ooze::Ooze() {
	type = buffType::NEGATIVE;
	announced = true;
}

// Java (:44-53).
void Ooze::storeInBundle(spd::Bundle& bundle) const {
	Buff::storeInBundle(bundle);
	bundle.putFloat(LEFT, left);
	bundle.putBool(ACTED, acted);
}

void Ooze::restoreFromBundle(spd::Bundle& bundle) {
	Buff::restoreFromBundle(bundle);
	left = bundle.getFloat(LEFT);
	acted = bundle.getBoolean(ACTED);
}

// Java (:55-58).
int32_t Ooze::icon() {
	return ui::BuffIndicator::OOZE;
}

// Java (:60-63).
float Ooze::iconFadePercent() {
	return spd::Math::max(0.0f, (DURATION - left) / DURATION);
}

// Java (:65-68).
spd::String Ooze::iconTextDisplay() {
	return spd::String(std::to_string(spd::Math::toInt(left)));
}

// Java (:70-73).
spd::String Ooze::desc() {
	return messages::Messages::get(messageClass(), "desc", dispTurns(left));
}

// Java (:75-79).
void Ooze::set(float left) {
	this->left = left;
	acted = false;
	if (target != nullptr) {
		target->needsIncomingDOTUpdate = true;
	}
}

// Java (:81-86).
void Ooze::extend(float duration) {
	left += duration;
	if (target != nullptr) {
		target->needsIncomingDOTUpdate = true;
	}
}

// Java (:88-113).
bool Ooze::act() {
	// washing away happens before debuff effects if debuff has gotten to act
	if (acted && Dungeon::level &&
	    Dungeon::level->water[static_cast<size_t>(target->pos)] &&
	    !target->flying) {
		detach();
	} else if (target->isAlive()) {
		acted = true;
		const int32_t depth = Dungeon::scalingDepth();
		if (depth > 5) {
			target->damage(1 + depth / 5, *this);
		} else if (depth == 5) {
			target->damage(1, *this);  // 1 dmg per turn vs Goo
		} else if (spd::Math::toInt(left) % 2 == 0) {
			target->damage(1, *this);  // 0.5 dmg per turn in sewers
		}

		if (!target->isAlive() && target == Dungeon::heroChar()) {
			Dungeon::fail(spd::findClass(javaClassName()));
			utils::GLog::n(
				messages::Messages::get(messageClass(), "ondeath"));
		}
		spend(TICK);
		left -= TICK;
		if (left <= 0.0f) {
			detach();
		}
	} else {
		detach();
	}
	if (Dungeon::level &&
	    Dungeon::level->water[static_cast<size_t>(target->pos)] &&
	    !target->flying) {
		detach();
	}
	target->needsIncomingDOTUpdate = true;
	return true;
}

// Java (:115-118).
void Ooze::detach() {
	if (target != nullptr) {
		target->needsIncomingDOTUpdate = true;
	}
	Buff::detach();
}

// Java (:120-130).
int32_t Ooze::totalIncomingDMG() {
	const int32_t depth = Dungeon::scalingDepth();
	if (depth > 5) {
		const int32_t dmg = 1 + depth / 5;
		return spd::Math::toInt(std::ceil(static_cast<double>(left)) *
		                       static_cast<double>(dmg));
	} else if (depth == 5) {
		return spd::Math::toInt(std::ceil(static_cast<double>(left)));
	} else {
		return spd::Math::toInt(std::ceil(static_cast<double>(left)) / 2.0);
	}
}

const char* Ooze::javaClassName() const {
	return kName;
}

bool Ooze::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Ooze::messageClass() const {
	static const messages::MessageClass kChain{kName, Buff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Ooze", Ooze);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
