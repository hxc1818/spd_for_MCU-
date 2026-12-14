// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Recharging (SPN v4.0.3), implementation. Recharging.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Recharging.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Recharging";

}  // namespace

// Java's instance initializer (:31-33).
Recharging::Recharging() {
	type = buffType::POSITIVE;
}

// Java (:35-38).
int32_t Recharging::icon() {
	return ui::BuffIndicator::RECHARGING;
}

// Java (:41-43): icon.hardlight(1, 1, 0). Image is unported.
void Recharging::tintIcon(watabou::noosa::Image& icon) {
	(void)icon;
	spd::throwJavaException(
		"UnsupportedOperationException",
		"Recharging::tintIcon: com.watabou.noosa.Image is not ported "
		"(Java: icon.hardlight(1, 1, 0), Recharging.java:42)");
}

// Java (:46-48).
float Recharging::iconFadePercent() {
	return Math::max(0.0f, (DURATION - visualcooldown()) / DURATION);
}

// Java (:55-57). A negative cooldown (possible after a big spend) clamps to
// itself, exactly like Java's min -- only the upper end is bounded.
float Recharging::remainder() {
	return Math::min(1.0f, cooldown());
}

const char* Recharging::javaClassName() const {
	return kName;
}

bool Recharging::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Recharging::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                            FlavourBuff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Recharging",
	Recharging);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
