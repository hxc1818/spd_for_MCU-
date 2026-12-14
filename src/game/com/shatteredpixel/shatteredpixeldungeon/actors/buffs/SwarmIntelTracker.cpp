// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// SwarmIntelTracker (SPN v4.0.3), implementation. The header owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/SwarmIntelTracker.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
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

const char* const kName = "com.shatteredpixel.shatteredpixeldungeon.actors."
                          "buffs.SwarmIntelTracker";

}  // namespace

// Java (:36-61): recompute the largest alert range among visible mobs, keep
// the 5-turn grace after it drops to zero, and schedule right after the next
// mob (lowestCooldown starts at 1, so never later than one turn).
bool SwarmIntelTracker::act() {
	if (!Dungeon::level) {
		spd::throwJavaException(
			"NullPointerException",
			"SwarmIntelTracker::act(): Dungeon.level is null (Java "
			"dereferenced it, SwarmIntelTracker.java:41)");
	}

	alertRange = 0;
	float lowestCooldown = 1.0f;
	for (const spd::Ref<mobs::Mob>& m : Dungeon::level->mobs) {
		if (!target->fieldOfView.empty() &&
		    target->fieldOfView.size() ==
		        static_cast<size_t>(Dungeon::level->length())) {
			if (m->pos < 0 ||
			    static_cast<size_t>(m->pos) >= target->fieldOfView.size()) {
				spd::throwJavaException(
					"ArrayIndexOutOfBoundsException",
					"SwarmIntelTracker::act(): mob pos %d outside fieldOfView "
					"(length %d), Java threw at SwarmIntelTracker.java:44",
					m->pos, static_cast<int>(target->fieldOfView.size()));
			}
			if (target->fieldOfView[static_cast<size_t>(m->pos)]) {
				alertRange = Math::max(alertRange, m->swarmAlertRange());
			}
		}
		if (m->cooldown() < lowestCooldown) {
			lowestCooldown = m->cooldown();
		}
	}

	if (alertRange > 0) {
		leftAtZero = 5.0f;
	} else {
		leftAtZero -= target->cooldown();
	}

	spend(lowestCooldown);
	return true;
}

// Java (:63-70): TARGETED while known, NONE once the grace expired.
int32_t SwarmIntelTracker::icon() {
	if (alertRange == 0 && leftAtZero <= 0.0f) {
		return ui::BuffIndicator::NONE;
	}
	return ui::BuffIndicator::TARGETED;
}

// Java (:72-75).
float SwarmIntelTracker::iconFadePercent() {
	return (12.0f - static_cast<float>(alertRange)) / 12.0f;
}

// Java (:77-84): brightness(0.5f) or resetColor(). Image is unported.
void SwarmIntelTracker::tintIcon(watabou::noosa::Image& icon) {
	(void)icon;
	spd::throwJavaException(
		"UnsupportedOperationException",
		"SwarmIntelTracker::tintIcon: com.watabou.noosa.Image is not ported "
		"(Java: icon.%s, SwarmIntelTracker.java:80-82)",
		alertRange == 0 ? "brightness(0.5f)" : "resetColor()");
}

// Java (:86-89).
spd::String SwarmIntelTracker::iconTextDisplay() {
	return spd::String(std::to_string(alertRange));
}

// Java (:91-94).
spd::String SwarmIntelTracker::desc() {
	return messages::Messages::get(messageClass(), "desc", alertRange);
}

// Java (:100-105).
void SwarmIntelTracker::storeInBundle(spd::Bundle& bundle) const {
	Buff::storeInBundle(bundle);
	bundle.putInt(ALERT_RANGE, alertRange);
	bundle.putFloat(LEFT, leftAtZero);
}

// Java (:107-112). getInt on a float -- the Java quirk is kept verbatim.
void SwarmIntelTracker::restoreFromBundle(spd::Bundle& bundle) {
	Buff::restoreFromBundle(bundle);
	alertRange = bundle.getInt(ALERT_RANGE);
	leftAtZero = static_cast<float>(bundle.getInt(LEFT));
}

const char* SwarmIntelTracker::javaClassName() const {
	return kName;
}

bool SwarmIntelTracker::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* SwarmIntelTracker::messageClass() const {
	static const messages::MessageClass kChain{kName, Buff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.SwarmIntelTracker",
	SwarmIntelTracker);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
