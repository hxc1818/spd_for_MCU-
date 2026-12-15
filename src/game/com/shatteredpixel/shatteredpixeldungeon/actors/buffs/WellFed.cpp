// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// WellFed (SPN v4.0.3), implementation. WellFed.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/WellFed.h"

#include <cstring>
#include <string>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Hunger.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.WellFed";

// Java: private static final String LEFT = "left"; (:102).
const char* const LEFT = "left";

// Linker anchor: WellFed reads Hunger only through its static constexpr
// STARVING (reset/fade), so no out-of-line Hunger symbol is referenced. The
// never-invoked thunk keeps Hunger.cpp -- and its registration -- in a static
// archive; the volatile read in reset() keeps the thunk.
spd::Ref<Hunger> (*volatile const kLinkHunger)() = []() {
	return spd::makeRef<Hunger>();
};

}  // namespace

// Java's instance initializer (:36-39).
WellFed::WellFed() {
	type = buffType::POSITIVE;
	announced = true;
}

// Java (:44-64).
bool WellFed::act() {
	left--;
	if (left < 0) {
		detach();
		if (hero::Hero* const hero = target->asHero()) {
			hero->resting = false;
		}
		return true;
	} else if (left % 18 == 0 && target->HP < target->HT) {
		target->HP += 1;
		// Java: target.sprite.showStatusWithIcon(CharSprite.POSITIVE, "1",
		// FloatingText.HEALING) (:54) -- sprite/FloatingText only.

		if (target->HP == target->HT) {
			if (hero::Hero* const hero = target->asHero()) {
				hero->resting = false;
			}
		}
	}

	// Java: spend(TICK / SaltCube.hungerGainMultiplier()); (:62). SaltCube is
	// unported; with no trinket equipped its level -1 factor is exactly 1f,
	// so the spend is TICK (the comment's "slows, but doesn't lessen" is moot).
	spend(TICK / 1.0f);
	return true;
}

// Java (:66-74).
void WellFed::reset() {
	(void)kLinkHunger;
	// Java: left = (int)Hunger.STARVING; -- heals 1 HP every 18 turns for 450
	// turns, 25 HP in total.
	left = static_cast<int32_t>(Hunger::STARVING);
	if (Dungeon::isChallenged(Challenges::NO_FOOD)) {
		// Java: 150 turns under the On Diet challenge.
		left /= 3;
	}
}

// Java (:76-78).
void WellFed::extend(float duration) {
	// Java's int += float narrows the sum back to int.
	left = static_cast<int32_t>(static_cast<float>(left) + duration);
}

// Java (:81-83).
int32_t WellFed::icon() {
	return ui::BuffIndicator::WELL_FED;
}

// Java (:86-88).
float WellFed::iconFadePercent() {
	return spd::Math::max(
		0.0f, (Hunger::STARVING - static_cast<float>(left)) / Hunger::STARVING);
}

// Java (:91-94).
spd::String WellFed::iconTextDisplay() {
	// Java: int visualLeft = (int)(left / SaltCube.hungerGainMultiplier());
	const int32_t visualLeft = static_cast<int32_t>(static_cast<float>(left) /
	                                                1.0f);
	return spd::String(std::to_string(visualLeft + 1));
}

// Java (:97-99).
spd::String WellFed::desc() {
	const int32_t visualLeft = static_cast<int32_t>(static_cast<float>(left) /
	                                                1.0f);
	return messages::Messages::get(messageClass(), "desc", visualLeft + 1);
}

// Java (:105-114).
void WellFed::storeInBundle(spd::Bundle& bundle) const {
	Buff::storeInBundle(bundle);
	bundle.putInt(LEFT, left);
}

void WellFed::restoreFromBundle(spd::Bundle& bundle) {
	Buff::restoreFromBundle(bundle);
	left = bundle.getInt(LEFT);
}

const char* WellFed::javaClassName() const {
	return kName;
}

bool WellFed::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* WellFed::messageClass() const {
	static const messages::MessageClass kChain{kName, Buff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.WellFed", WellFed);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
