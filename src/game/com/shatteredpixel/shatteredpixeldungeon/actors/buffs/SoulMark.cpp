// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// SoulMark (SPN v4.0.3), implementation. SoulMark.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/SoulMark.h"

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

// Java (:42-45): icon.hardlight(0.5f, 0.2f, 1f). Image is unported.
void SoulMark::tintIcon(watabou::noosa::Image& icon) {
	(void)icon;
	spd::throwJavaException(
		"UnsupportedOperationException",
		"SoulMark::tintIcon: com.watabou.noosa.Image is not ported (Java: "
		"icon.hardlight(0.5f, 0.2f, 1f), SoulMark.java:44)");
}

// Java (:47-50).
float SoulMark::iconFadePercent() {
	return Math::max(0.0f, (DURATION - visualcooldown()) / DURATION);
}

// Java (:52-56): add/remove CharSprite.State.MARKED.
void SoulMark::fx(bool on) {
	if (target != nullptr && target->sprite != nullptr) {
		spd::throwJavaException(
			"UnsupportedOperationException",
			"SoulMark::fx(%s): com.shatteredpixel.shatteredpixeldungeon."
			"sprites.CharSprite is not ported (Java: sprite.%s(State.MARKED), "
			"SoulMark.java:54-55)",
			on ? "true" : "false", on ? "add" : "remove");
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
