// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Slow (SPN v4.0.3), implementation. Slow.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Slow.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Slow";

}  // namespace

// Java's instance initializer (:29-32).
Slow::Slow() {
	type = buffType::NEGATIVE;
	announced = true;
}

// Java (:37-39): BuffIndicator.TIME.
int32_t Slow::icon() {
	return ui::BuffIndicator::TIME;
}

// Java (:42-44): icon.hardlight(1f, 0.33f, 0.2f). Image is unported, so the
// visual tint has no representable effect; refusing keeps it visible.
void Slow::tintIcon(watabou::noosa::Image& icon) {
	(void)icon;
	spd::throwJavaException(
		"UnsupportedOperationException",
		"Slow::tintIcon: com.watabou.noosa.Image is not ported (Java: "
		"icon.hardlight(1f, 0.33f, 0.2f), Slow.java:43)");
}

// Java (:47-49): Math.max(0, (DURATION - visualcooldown()) / DURATION),
// float arithmetic end to end.
float Slow::iconFadePercent() {
	return Math::max(0.0f, (DURATION - visualcooldown()) / DURATION);
}

const char* Slow::javaClassName() const {
	return kName;
}

bool Slow::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Slow::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                            FlavourBuff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Slow", Slow);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
