// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Adrenaline (SPN v4.0.3), implementation. Adrenaline.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Adrenaline.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Adrenaline";

}  // namespace

// Java's instance initializer (:29-33).
Adrenaline::Adrenaline() {
	type = buffType::POSITIVE;
	announced = true;
}

// Java (:37-40).
int32_t Adrenaline::icon() {
	return ui::BuffIndicator::UPGRADE;
}

// Java (:42-45): icon.hardlight(1, 0, 0). Image is unported.
void Adrenaline::tintIcon(watabou::noosa::Image& icon) {
	(void)icon;
	spd::throwJavaException(
		"UnsupportedOperationException",
		"Adrenaline::tintIcon: com.watabou.noosa.Image is not ported "
		"(Java: icon.hardlight(1, 0, 0), Adrenaline.java:44)");
}

// Java (:47-50).
float Adrenaline::iconFadePercent() {
	return Math::max(0.0f, (DURATION - visualcooldown()) / DURATION);
}

const char* Adrenaline::javaClassName() const {
	return kName;
}

bool Adrenaline::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Adrenaline::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                            FlavourBuff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Adrenaline",
	Adrenaline);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
