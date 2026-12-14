// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Hex (SPN v4.0.3), implementation. Hex.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Hex.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Hex";

}  // namespace

// Java's instance initializer (:30-33).
Hex::Hex() {
	type = buffType::NEGATIVE;
	announced = true;
}

// Java (:35-38).
int32_t Hex::icon() {
	return ui::BuffIndicator::HEX;
}

// Java (:40-43).
float Hex::iconFadePercent() {
	return Math::max(0.0f, (DURATION - visualcooldown()) / DURATION);
}

const char* Hex::javaClassName() const {
	return kName;
}

bool Hex::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Hex::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                            FlavourBuff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Hex", Hex);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
