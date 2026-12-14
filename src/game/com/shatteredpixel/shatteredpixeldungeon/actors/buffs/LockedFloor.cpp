// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// LockedFloor (SPN v4.0.3), implementation. LockedFloor.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/LockedFloor.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.LockedFloor";

// Java: private final String LEFT = "left"; (:61).
const char* const LEFT = "left";

}  // namespace

// Java's field initializer (:33): 20 turns under the stronger-bosses
// challenge, 50 otherwise. Challenges is a static mask, so no level needed.
LockedFloor::LockedFloor() {
	left = Dungeon::isChallenged(Challenges::STRONGER_BOSSES) ? 20.0f : 50.0f;
}

// Java (:35-46): spend, detach when the floor unlocked, decay `left`.
bool LockedFloor::act() {
	spend(TICK);

	if (!Dungeon::level) {
		spd::throwJavaException(
			"NullPointerException",
			"LockedFloor::act(): Dungeon.level is null (Java dereferenced "
			"Dungeon.level.locked, LockedFloor.java:39)");
	}
	if (!Dungeon::level->locked) {
		detach();
	}

	if (left >= 1.0f) {
		left--;
	}

	return true;
}

// Java (:48-51): capped at 50, never below what is already there.
void LockedFloor::addTime(float time) {
	left += time;
	left = Math::min(left, 50.0f);
}

// Java (:53-55): can go negative.
void LockedFloor::removeTime(float time) {
	left -= time;
}

// Java (:57-59).
bool LockedFloor::regenOn() {
	return left >= 1.0f;
}

// Java (:63-73): the key is written and read unconditionally.
void LockedFloor::storeInBundle(spd::Bundle& bundle) const {
	Buff::storeInBundle(bundle);
	bundle.putFloat(LEFT, left);
}

void LockedFloor::restoreFromBundle(spd::Bundle& bundle) {
	Buff::restoreFromBundle(bundle);
	left = bundle.getFloat(LEFT);
}

// Java (:75-78).
int32_t LockedFloor::icon() {
	return ui::BuffIndicator::LOCKED_FLOOR;
}

const char* LockedFloor::javaClassName() const {
	return kName;
}

bool LockedFloor::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* LockedFloor::messageClass() const {
	static const messages::MessageClass kChain{kName, Buff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.LockedFloor",
	LockedFloor);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
