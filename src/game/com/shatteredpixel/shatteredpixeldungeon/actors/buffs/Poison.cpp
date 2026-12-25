// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Poison (SPN v4.0.3), implementation. Poison.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Poison.h"

#include "game/com/watabou/noosa/Image.h"

#include <cmath>
#include <cstring>
#include <string>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/CellEmitter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/PoisonParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/noosa/particles/Emitter.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Poison";
const char* const LEFT = "left";

}  // namespace

// Java's instance initializer (:41-44).
Poison::Poison() {
	type = buffType::NEGATIVE;
	announced = true;
}

// Java (:46-55).
void Poison::storeInBundle(spd::Bundle& bundle) const {
	Buff::storeInBundle(bundle);
	bundle.putFloat(LEFT, left);
}

void Poison::restoreFromBundle(spd::Bundle& bundle) {
	Buff::restoreFromBundle(bundle);
	left = bundle.getFloat(LEFT);
}

// Java (:56-60): set keeps the LONGEST duration.
void Poison::set(float duration) {
	left = spd::Math::max(duration, left);
	if (target != nullptr) {
		target->needsIncomingDOTUpdate = true;
	}
}

// Java (:62-66).
void Poison::extend(float duration) {
	left += duration;
	if (target != nullptr) {
		target->needsIncomingDOTUpdate = true;
	}
}

// Java (:68-70).
void Poison::delay(float turns) {
	spend(turns);
}

// Java (:72-75).
int32_t Poison::icon() {
	return ui::BuffIndicator::POISON;
}

// Java (:77-80).
void Poison::tintIcon(watabou::noosa::Image& icon) {
	icon.hardlight(0.6f, 0.2f, 0.6f);
}

// Java (:82-85).
spd::String Poison::iconTextDisplay() {
	return spd::String(std::to_string(spd::Math::toInt(left)));
}

// Java (:87-90).
spd::String Poison::desc() {
	return messages::Messages::get(messageClass(), "desc", dispTurns(left));
}

// Java (:92-100) -- the null-sprite quirk is Java's own: the buff attached in
// super.attachTo, but the method still returns false because the particle
// burst is skipped.
bool Poison::attachTo(Char& target) {
	const bool attached = Buff::attachTo(target);
	if (attached && target.sprite != nullptr) {
		if (watabou::noosa::particles::Emitter* const e =
		        effects::CellEmitter::center(target.pos)) {
			e->burst(effects::particles::PoisonParticle::SPLASH, 5);
		}
		return true;
	}
	return false;
}

// Java (:102-105).
void Poison::detach() {
	if (target != nullptr) {
		target->needsIncomingDOTUpdate = true;
	}
	Buff::detach();
}

// Java (:107-125).
bool Poison::act() {
	if (target->isAlive()) {
		// effectively reduces dmg by 1 for every 3 duration
		// 1, 1, 2, 2, 2, 3, 3, 3, 4
		// 1, 1, 1, 2, 2, 2, 3, 3, 3
		target->damage(spd::Math::toInt((left - 1.0f) / 3.0f) + 1, *this);
		spend(TICK);

		if ((left -= TICK) <= 0.0f) {
			detach();
		}
		target->needsIncomingDOTUpdate = true;
	} else {
		detach();
	}
	return true;
}

// Java (:127-134).
int32_t Poison::totalIncomingDMG() {
	int32_t total = 0;
	for (int32_t i = spd::Math::toInt(static_cast<double>(
		     std::ceil(static_cast<double>(left))));
	     i > 0; i--) {
		total += i / 3 + 1;
	}
	return total;
}

const char* Poison::javaClassName() const {
	return kName;
}

bool Poison::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Poison::messageClass() const {
	static const messages::MessageClass kChain{kName, Buff::messageClass()};
	return &kChain;
}

// Java (:125-130): the Hero.Doom body.
void Poison::onDeath() {
	Badges::validateDeathFromPoison();
	Dungeon::fail(spd::findClass(javaClassName()));
	utils::GLog::n(messages::Messages::get(messageClass(), "ondeath"));
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Poison", Poison);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
