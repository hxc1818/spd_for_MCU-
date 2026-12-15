// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// EnhancedRings (SPN v4.0.3), implementation. EnhancedRings.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/EnhancedRings.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/watabou/noosa/Image.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.EnhancedRings";

}  // namespace

// Java's instance initializer (:33-35).
EnhancedRings::EnhancedRings() {
	type = buffType::POSITIVE;
}

// Java (:37-44).
bool EnhancedRings::attachTo(Char& target) {
	if (FlavourBuff::attachTo(target)) {
		if (&target == Dungeon::hero.get()) {
			static_cast<hero::Hero&>(target).updateHT(false);
		}
		return true;
	}
	return false;
}

// Java (:46-50): super first, then the same stat refresh.
void EnhancedRings::detach() {
	FlavourBuff::detach();
	if (target == Dungeon::hero.get()) {
		if (target == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"EnhancedRings::detach: target and Dungeon.hero are both "
				"null (Java NPE'd at the (Hero) cast, EnhancedRings.java:49)");
		}
		static_cast<hero::Hero&>(*target).updateHT(false);
	}
}

// Java (:52-55).
int32_t EnhancedRings::icon() {
	return ui::BuffIndicator::UPGRADE;
}

// Java (:57-60): icon.hardlight(0, 1, 0).
void EnhancedRings::tintIcon(watabou::noosa::Image& icon) {
	icon.hardlight(0.0f, 1.0f, 0.0f);
}

// Java (:62-66): 3*points scaled fade; a null hero is Java's NPE.
float EnhancedRings::iconFadePercent() {
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"EnhancedRings::iconFadePercent: Dungeon.hero is null (Java "
			"NPE'd at hero.pointsInTalent, EnhancedRings.java:64)");
	}
	const float max = static_cast<float>(
		3 * Dungeon::hero->pointsInTalent(hero::Talent::ENHANCED_RINGS));
	return spd::Math::max(0.0f, (max - visualcooldown()) / max);
}

const char* EnhancedRings::javaClassName() const {
	return kName;
}

bool EnhancedRings::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* EnhancedRings::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                            FlavourBuff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.EnhancedRings",
	EnhancedRings);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
