// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Roots (SPN v4.0.3), implementation. Roots.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Roots.h"

#include <cstring>

#include "compat/java_math.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Roots";

}  // namespace

// Java's instance initializer (:31-34).
Roots::Roots() {
	type = buffType::NEGATIVE;
	announced = true;
}

// Java (:36-44): a flying char refuses the attach (and is never rooted);
// otherwise the flag is set only after the buff really attached.
bool Roots::attachTo(Char& target) {
	if (target.flying) {
		return false;
	}
	if (!FlavourBuff::attachTo(target)) {
		return false;
	}
	target.rooted = true;
	return true;
}

// Java (:46-50): clear the flag unconditionally, then the normal detach.
void Roots::detach() {
	if (target != nullptr) {
		target->rooted = false;
	}
	FlavourBuff::detach();
}

// Java (:52-55).
int32_t Roots::icon() {
	return ui::BuffIndicator::ROOTS;
}

// Java (:57-60).
float Roots::iconFadePercent() {
	return Math::max(0.0f, (DURATION - visualcooldown()) / DURATION);
}

const char* Roots::javaClassName() const {
	return kName;
}

bool Roots::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Roots::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                            FlavourBuff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Roots", Roots);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
