// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Doom (SPN v4.0.3), implementation. Doom.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Doom.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Doom";

}  // namespace

// Java's instance initializer (:29-32).
Doom::Doom() {
	type = buffType::NEGATIVE;
	announced = true;
}

// Java (:34-38): sprite add/remove DARKENED. CharSprite is unported.
void Doom::fx(bool on) {
	if (target != nullptr && target->sprite != nullptr) {
		spd::throwJavaException(
			"UnsupportedOperationException",
			"Doom::fx(%s): com.shatteredpixel.shatteredpixeldungeon.sprites."
			"CharSprite is not ported (Java: sprite.%s(State.DARKENED), "
			"Doom.java:36-37)",
			on ? "true" : "false", on ? "add" : "remove");
	}
}

// Java (:40-43).
int32_t Doom::icon() {
	return ui::BuffIndicator::CORRUPT;
}

const char* Doom::javaClassName() const {
	return kName;
}

bool Doom::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Doom::messageClass() const {
	static const messages::MessageClass kChain{kName, Buff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Doom", Doom);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
