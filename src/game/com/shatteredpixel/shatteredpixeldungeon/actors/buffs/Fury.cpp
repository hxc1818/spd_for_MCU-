// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Fury (SPN v4.0.3), implementation. Fury.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Fury.h"

#include <cstring>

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
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Fury";

}  // namespace

// Java: public static float LEVEL = 0.5f; (:28).
float Fury::LEVEL = 0.5f;

// Java's instance initializer (:30-33).
Fury::Fury() {
	type = buffType::POSITIVE;
	announced = true;
}

// Java (:35-44): leave once the target is above the threshold, then spend a
// tick. Note the detach does NOT return early -- the tick is still spent in
// Java, and a detached buff's spend is harmless.
bool Fury::act() {
	if (target->HP > target->HT * LEVEL) {
		detach();
	}
	spend(TICK);
	return true;
}

// Java (:46-49).
int32_t Fury::icon() {
	return ui::BuffIndicator::FURY;
}

const char* Fury::javaClassName() const {
	return kName;
}

bool Fury::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Fury::messageClass() const {
	static const messages::MessageClass kChain{kName, Buff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Fury", Fury);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
