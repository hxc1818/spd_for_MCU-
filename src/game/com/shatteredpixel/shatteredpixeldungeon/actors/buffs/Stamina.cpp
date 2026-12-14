// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Stamina (SPN v4.0.3), implementation. Stamina.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Stamina.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Stamina";

}  // namespace

// Java's instance initializer (:31-33).
Stamina::Stamina() {
	type = buffType::POSITIVE;
}

// Java (:35-38): reuses HASTE's icon id.
int32_t Stamina::icon() {
	return ui::BuffIndicator::HASTE;
}

// Java (:40-43): icon.hardlight(0.5f, 1f, 0.5f). Image is unported.
void Stamina::tintIcon(watabou::noosa::Image& icon) {
	(void)icon;
	spd::throwJavaException(
		"UnsupportedOperationException",
		"Stamina::tintIcon: com.watabou.noosa.Image is not ported "
		"(Java: icon.hardlight(0.5f, 1f, 0.5f), Stamina.java:42)");
}

// Java (:45-48).
float Stamina::iconFadePercent() {
	return Math::max(0.0f, (DURATION - visualcooldown()) / DURATION);
}

const char* Stamina::javaClassName() const {
	return kName;
}

bool Stamina::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Stamina::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                            FlavourBuff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Stamina", Stamina);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
