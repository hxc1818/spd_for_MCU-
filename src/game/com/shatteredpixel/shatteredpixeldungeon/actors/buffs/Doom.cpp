// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Doom (SPN v4.0.3), implementation. Doom.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Doom.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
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

// Java (:34-38): add/remove CharSprite.State.DARKENED, and only remove it
// while the target is not invisible. The port's sprite is a non-owning
// back-reference: null headless is a no-op (Java would NPE), a real one runs
// the exact calls.
void Doom::fx(bool on) {
	if (target == nullptr || target->sprite == nullptr) {
		return;
	}
	if (on) {
		target->sprite->add(sprites::CharSprite::State::DARKENED);
	} else if (target->invisible == 0) {
		target->sprite->remove(sprites::CharSprite::State::DARKENED);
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
