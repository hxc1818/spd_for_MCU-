// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// HeroDisguise (SPN v4.0.3), implementation. HeroDisguise.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/HeroDisguise.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.HeroDisguise";

// Java's private save key (:70).
const char* const CLASS = "class";

}  // namespace

// Java: public static float DURATION = 1000f; (:41).
float HeroDisguise::DURATION = 1000.0f;

// Java's instance initializer (:34-36).
HeroDisguise::HeroDisguise() {
	announced = true;
}

// Java (:44-46).
std::optional<hero::HeroClass> HeroDisguise::getDisguise() const {
	return cls_;
}

// Java (:48-51): BuffIndicator.DISGUISE (71) is not in the ported constants,
// and ui/BuffIndicator.h is read-only in this wave.
int32_t HeroDisguise::icon() {
	return ui::BuffIndicator::NONE;
}

// Java (:53-56).
float HeroDisguise::iconFadePercent() {
	return spd::Math::max(0.0f, (DURATION - visualcooldown()) / DURATION);
}

// Java (:58-68): only a Hero with a HeroSprite is touched. SEAM: CharSprite/
// HeroSprite are unported. With the headless null sprite the guard is false
// and nothing happens, exactly like Java with no sprite would NPE at the
// second instanceof; a real sprite refuses loudly.
void HeroDisguise::fx(bool on) {
	if (target == nullptr || target->asHero() == nullptr) {
		return;
	}
	if (target->sprite == nullptr) {
		return;
	}
	spd::throwJavaException(
		"UnsupportedOperationException",
		"HeroDisguise::fx(%s): HeroSprite and GameScene.updateAvatar are not "
		"ported (HeroDisguise.java:59-67)",
		on ? "true" : "false");
}

// Java (:70-82). Bundle::put(key, Enum) writes nothing for null, and
// getEnum falls back to constants[0] on a missing key -- both Java's.
void HeroDisguise::storeInBundle(spd::Bundle& bundle) const {
	FlavourBuff::storeInBundle(bundle);
	if (cls_.has_value()) {
		bundle.putEnum(CLASS, hero::heroClassName(*cls_));
	}
}

void HeroDisguise::restoreFromBundle(spd::Bundle& bundle) {
	FlavourBuff::restoreFromBundle(bundle);
	const int index = bundle.getEnum(CLASS, hero::HERO_CLASS_NAMES,
	                                 hero::HERO_CLASS_COUNT);
	cls_ = static_cast<hero::HeroClass>(index);
}

const char* HeroDisguise::javaClassName() const {
	return kName;
}

bool HeroDisguise::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* HeroDisguise::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                            FlavourBuff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.HeroDisguise",
	HeroDisguise);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
