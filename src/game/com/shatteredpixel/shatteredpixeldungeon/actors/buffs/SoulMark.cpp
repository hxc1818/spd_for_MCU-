// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// SoulMark (SPN v4.0.3), implementation. SoulMark.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/SoulMark.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.SoulMark";

}  // namespace

// Java's instance initializer (:32-35).
SoulMark::SoulMark() {
	type = buffType::NEGATIVE;
	announced = true;
}

// Java (:37-40).
int32_t SoulMark::icon() {
	return ui::BuffIndicator::INVERT_MARK;
}

// Java (:42-45): icon.hardlight(0.5f, 0.2f, 1f).
void SoulMark::tintIcon(watabou::noosa::Image& icon) {
	icon.hardlight(0.5f, 0.2f, 1.0f);
}

// Java (:47-50).
float SoulMark::iconFadePercent() {
	return Math::max(0.0f, (DURATION - visualcooldown()) / DURATION);
}

// Java (:52-56): add/remove CharSprite.State.MARKED. Java dereferences the
// sprite unconditionally; the headless port keeps the null-sprite no-op the
// rest of the buffs use.
void SoulMark::fx(bool on) {
	if (target != nullptr && target->sprite != nullptr) {
		if (on) {
			target->sprite->add(sprites::CharSprite::State::MARKED);
		} else {
			target->sprite->remove(sprites::CharSprite::State::MARKED);
		}
	}
}

const char* SoulMark::javaClassName() const {
	return kName;
}

bool SoulMark::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* SoulMark::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                            FlavourBuff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.SoulMark", SoulMark);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
