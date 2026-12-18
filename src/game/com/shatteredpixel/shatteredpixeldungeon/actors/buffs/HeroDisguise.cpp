// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// HeroDisguise (SPN v4.0.3), implementation. HeroDisguise.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/HeroDisguise.h"

#include <cstddef>
#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/HeroSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/StatusPane.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

using spd::game::com::watabou::utils::Random;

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

// Java (:48-51).
int32_t HeroDisguise::icon() {
	return ui::BuffIndicator::DISGUISE;
}

// Java (:53-56).
float HeroDisguise::iconFadePercent() {
	return spd::Math::max(0.0f, (DURATION - visualcooldown()) / DURATION);
}

// Java (:58-68).
void HeroDisguise::fx(bool on) {
	if (target == nullptr) {
		return;
	}
	hero::Hero* const hero = target->asHero();
	if (hero == nullptr) {
		return;
	}
	// Java's second test is `target.sprite instanceof HeroSprite`. The port has
	// no RTTI; the hero's sprite is created as a HeroSprite by GameScene, and
	// Hero.cpp casts it the same way (Hero::sprint), so a non-null hero sprite
	// is treated as one.
	if (target->sprite == nullptr) {
		return;
	}

	// Java: if (cls == null) do { cls = Random.oneOf(HeroClass.values()); }
	//       while (cls == ((Hero) target).heroClass);
	if (!cls_.has_value()) {
		hero::HeroClass values[hero::HERO_CLASS_COUNT];
		for (int32_t i = 0; i < hero::HERO_CLASS_COUNT; ++i) {
			values[i] = static_cast<hero::HeroClass>(i);
		}
		do {
			cls_ = Random::oneOf(
				values, static_cast<std::size_t>(hero::HERO_CLASS_COUNT));
		} while (*cls_ == hero->heroClass);
	}

	sprites::HeroSprite* const sprite =
		static_cast<sprites::HeroSprite*>(target->sprite);
	if (on) {
		sprite->disguise(*cls_);
	} else {
		sprite->disguise(hero->heroClass);
	}
	// Java: GameScene.updateAvatar();
	// TODO(Wave 51 lane C): scenes/GameScene.* -- add the one-line hook
	//   if (scene != nullptr && scene->statusPane_ != nullptr)
	//       HeroDisguise::updateAvatar(*scene->statusPane_);
	// and call it here. GameScene owns its StatusPane privately; the
	// StatusPane-side refresh is updateAvatar(StatusPane&) below.
}

// Port-only: the StatusPane half of Java's GameScene.updateAvatar()
// (GameScene.java:1356-1358).
void HeroDisguise::updateAvatar(ui::StatusPane& status) {
	status.updateAvatar();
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
