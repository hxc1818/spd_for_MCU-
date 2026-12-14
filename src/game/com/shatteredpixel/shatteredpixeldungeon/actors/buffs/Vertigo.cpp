// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Vertigo (SPN v4.0.3), implementation. Vertigo.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Vertigo.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Vertigo";

}  // namespace

// Java's instance initializer (:30-33).
Vertigo::Vertigo() {
	type = buffType::NEGATIVE;
	announced = true;
}

// Java (:35-38).
int32_t Vertigo::icon() {
	return ui::BuffIndicator::VERTIGO;
}

// Java (:40-43).
float Vertigo::iconFadePercent() {
	return Math::max(0.0f, (DURATION - visualcooldown()) / DURATION);
}

const char* Vertigo::javaClassName() const {
	return kName;
}

bool Vertigo::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Vertigo::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                            FlavourBuff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Vertigo", Vertigo);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
