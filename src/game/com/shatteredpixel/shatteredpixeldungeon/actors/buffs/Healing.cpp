// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Healing (SPN v4.0.3), implementation. Healing.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Healing.h"

#include <cstring>
#include <string>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/VialOfBlood.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/watabou/utils/GameMath.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Healing";
const char* const LEFT = "left";
const char* const PERCENT = "percent";
const char* const FLAT = "flat";
const char* const VIAL_LEVEL = "vial_level";

}  // namespace

// Java's instance initializer (:40-45): acts just before the hero, POSITIVE.
Healing::Healing() {
	actPriority_ = Actor::HERO_PRIO - 1;
	type = buffType::POSITIVE;
}

// Java (:52-77).
bool Healing::act() {
	if (target->HP < target->HT) {
		target->HP = spd::Math::min(target->HT, target->HP + healingThisTick());

		if (target->HP == target->HT) {
			if (hero::Hero* const hero = target->asHero()) {
				hero->resting = false;
			}
		}
	}

	// Java: target.sprite.showStatusWithIcon(...) -- sprite-only.

	healingLeft -= healingThisTick();

	if (healingLeft <= 0) {
		if (hero::Hero* const hero = target->asHero()) {
			hero->resting = false;
		}
		detach();
	}

	spend(TICK);
	return true;
}

// Java (:79-89): gate(1, round(pool*percent) + flat, pool), then the vial cap.
int Healing::healingThisTick() {
	int heal = spd::Math::toInt(spd::game::com::watabou::utils::GameMath::gate(
		1.0f,
		static_cast<float>(spd::Math::round(
			static_cast<float>(healingLeft) * percentHealPerTick)) +
			static_cast<float>(flatHealPerTick),
		static_cast<float>(healingLeft)));
	if (bloodVialLimitingLevel != -1) {
		const int32_t maxHeal =
			items::trinkets::VialOfBlood::maxHealPerTurn(
				bloodVialLimitingLevel);
		if (heal > maxHeal) {
			heal = maxHeal;
		}
	}
	return heal;
}

// Java (:91-93).
void Healing::setHeal(int amount, float percentPerTick, int flatPerTick) {
	setHeal(amount, percentPerTick, flatPerTick, false);
}

// Java (:95-109).
void Healing::setHeal(int amount, float percentPerTick, int flatPerTick,
                      bool applyVialEffect) {
	if (applyVialEffect &&
	    items::trinkets::VialOfBlood::delayBurstHealing()) {
		amount = spd::Math::round(
			static_cast<float>(amount) *
			items::trinkets::VialOfBlood::totalHealMultiplier());
		bloodVialLimitingLevel =
			items::trinkets::VialOfBlood::bloodVialLevel();
	} else {
		bloodVialLimitingLevel = -1;
	}
	// multiple sources of healing do not overlap, but do combine the best of
	// their properties
	healingLeft = spd::Math::max(healingLeft, amount);
	percentHealPerTick = spd::Math::max(percentHealPerTick, percentPerTick);
	flatHealPerTick = spd::Math::max(flatHealPerTick, flatPerTick);
}

// Java (:111-113).
void Healing::increaseHeal(int amount) {
	healingLeft += amount;
}

// Java (:115-120) -- CharSprite only.
void Healing::fx(bool on) {
	if (target == nullptr || target->sprite == nullptr) {
		return;
	}
	if (on) {
		target->sprite->add(sprites::CharSprite::State::HEALING);
	} else {
		target->sprite->remove(sprites::CharSprite::State::HEALING);
	}
}

// Java (:122-143).
void Healing::storeInBundle(spd::Bundle& bundle) const {
	Buff::storeInBundle(bundle);
	bundle.putInt(LEFT, healingLeft);
	bundle.putFloat(PERCENT, percentHealPerTick);
	bundle.putInt(FLAT, flatHealPerTick);
	bundle.putInt(VIAL_LEVEL, bloodVialLimitingLevel);
}

void Healing::restoreFromBundle(spd::Bundle& bundle) {
	Buff::restoreFromBundle(bundle);
	healingLeft = bundle.getInt(LEFT);
	percentHealPerTick = bundle.getFloat(PERCENT);
	flatHealPerTick = bundle.getInt(FLAT);
	// pre-v4.0
	if (bundle.contains(VIAL_LEVEL)) {
		bloodVialLimitingLevel = bundle.getInt(VIAL_LEVEL);
	}
}

// Java (:145-148).
int32_t Healing::icon() {
	return ui::BuffIndicator::HEALING;
}

// Java (:150-153).
spd::String Healing::iconTextDisplay() {
	return spd::String(std::to_string(healingLeft));
}

// Java (:155-158).
spd::String Healing::desc() {
	return messages::Messages::get(messageClass(), "desc", healingThisTick(),
	                               healingLeft);
}

const char* Healing::javaClassName() const {
	return kName;
}

bool Healing::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Healing::messageClass() const {
	static const messages::MessageClass kChain{kName, Buff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Healing", Healing);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
