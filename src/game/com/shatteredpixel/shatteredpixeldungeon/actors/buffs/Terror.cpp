// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Terror (SPN v4.0.3), implementation. Terror.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Terror.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Terror";

// Java: private static final String OBJECT = "object"; (:31).
const char* const OBJECT = "object";

}  // namespace

// Java's instance initializer (:35-38).
Terror::Terror() {
	type = buffType::NEGATIVE;
	announced = true;
}

// Java (:40-44): super, then the object id -- always, even when 0.
void Terror::storeInBundle(spd::Bundle& bundle) const {
	FlavourBuff::storeInBundle(bundle);
	bundle.putInt(OBJECT, object);
}

// Java (:46-50): an absent key reads 0, Java's opt-style getInt.
void Terror::restoreFromBundle(spd::Bundle& bundle) {
	FlavourBuff::restoreFromBundle(bundle);
	object = bundle.getInt(OBJECT);
}

// Java (:52-55).
int32_t Terror::icon() {
	return ui::BuffIndicator::TERROR;
}

// Java (:57-60).
float Terror::iconFadePercent() {
	return Math::max(0.0f, (DURATION - visualcooldown()) / DURATION);
}

// Java (:64-73): the first hit is ignored, then each hit spends 5 turns and
// detaches once nothing is left.
void Terror::recover() {
	if (ignoreNextHit) {
		ignoreNextHit = false;
		return;
	}
	spend(-5.0f);
	if (cooldown() <= 0.0f) {
		detach();
	}
}

// The Buff.h seam for Java's public `object` field.
int32_t Terror::buffObject() const {
	return object;
}

const char* Terror::javaClassName() const {
	return kName;
}

bool Terror::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Terror::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                            FlavourBuff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Terror", Terror);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
