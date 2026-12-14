// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Haste (SPN v4.0.3), implementation. Haste.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Haste.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Haste";

}  // namespace

// Java's instance initializer (:29-31).
Haste::Haste() {
	type = buffType::POSITIVE;
}

// Java (:35-38).
int32_t Haste::icon() {
	return ui::BuffIndicator::HASTE;
}

// Java (:41-43): icon.hardlight(1f, 0.8f, 0f). Image is unported.
void Haste::tintIcon(watabou::noosa::Image& icon) {
	(void)icon;
	spd::throwJavaException(
		"UnsupportedOperationException",
		"Haste::tintIcon: com.watabou.noosa.Image is not ported (Java: "
		"icon.hardlight(1f, 0.8f, 0f), Haste.java:42)");
}

// Java (:46-48).
float Haste::iconFadePercent() {
	return Math::max(0.0f, (DURATION - visualcooldown()) / DURATION);
}

const char* Haste::javaClassName() const {
	return kName;
}

bool Haste::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Haste::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                            FlavourBuff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Haste", Haste);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
