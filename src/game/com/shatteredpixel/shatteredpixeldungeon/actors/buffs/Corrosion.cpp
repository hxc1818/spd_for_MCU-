// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Corrosion (SPN v4.0.3), implementation. Corrosion.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Corrosion.h"

#include "game/com/watabou/noosa/Image.h"

#include <cmath>
#include <cstring>
#include <string>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Corrosion";
const char* const DAMAGE = "damage";
const char* const LEFT = "left";
const char* const SOURCE = "source";

}  // namespace

// Java's instance initializer (:51-54).
Corrosion::Corrosion() {
	type = buffType::NEGATIVE;
	announced = true;
}

// Java (:56-68).
void Corrosion::storeInBundle(spd::Bundle& bundle) const {
	Buff::storeInBundle(bundle);
	bundle.putFloat(DAMAGE, damage);
	bundle.putFloat(LEFT, left);
	bundle.putClass(SOURCE, source);
}

void Corrosion::restoreFromBundle(spd::Bundle& bundle) {
	Buff::restoreFromBundle(bundle);
	damage = bundle.getFloat(DAMAGE);
	left = bundle.getFloat(LEFT);
	source = bundle.getClass(SOURCE);
}

// Java (:70-72).
void Corrosion::set(float duration, int damage) {
	set(duration, damage, nullptr);
}

// Java (:74-79): the strongest of each property wins.
void Corrosion::set(float duration, int damage, const spd::Class* source) {
	this->left = spd::Math::max(duration, left);
	if (this->damage < static_cast<float>(damage)) {
		this->damage = static_cast<float>(damage);
	}
	this->source = source;
	if (target != nullptr) {
		target->needsIncomingDOTUpdate = true;
	}
}

// Java (:81-86).
void Corrosion::extend(float duration) {
	left += duration;
	if (target != nullptr) {
		target->needsIncomingDOTUpdate = true;
	}
}

// Java (:88-91).
int32_t Corrosion::icon() {
	return ui::BuffIndicator::POISON;
}

// Java (:93-96).
void Corrosion::tintIcon(watabou::noosa::Image& icon) {
	icon.hardlight(1.0f, 0.5f, 0.0f);
}

// Java (:98-101).
spd::String Corrosion::iconTextDisplay() {
	return spd::String(std::to_string(spd::Math::toInt(damage)));
}

// Java (:103-106).
spd::String Corrosion::desc() {
	return messages::Messages::get(messageClass(), "desc", dispTurns(left),
	                               spd::Math::toInt(damage));
}

// Java (:108-128).
bool Corrosion::act() {
	if (target->isAlive()) {
		target->damage(spd::Math::toInt(damage), *this);
		if (damage < static_cast<float>(Dungeon::scalingDepth() / 2) + 2.0f) {
			damage++;
		} else {
			damage += 0.5f;
		}

		spend(TICK);
		if ((left -= TICK) <= 0.0f) {
			detach();
		}
	} else {
		detach();
	}

	target->needsIncomingDOTUpdate = true;
	return true;
}

// Java (:130-134).
void Corrosion::detach() {
	if (target != nullptr) {
		target->needsIncomingDOTUpdate = true;
	}
	Buff::detach();
}

// Java (:143-154): same growth as act(), for ceil(left) turns.
int32_t Corrosion::totalIncomingDMG() {
	int32_t total = 0;
	float curDMG = damage;
	for (int32_t i = spd::Math::toInt(std::ceil(static_cast<double>(left)));
	     i > 0; i--) {
		total += spd::Math::toInt(curDMG);
		if (curDMG < static_cast<float>(Dungeon::scalingDepth() / 2) + 2.0f) {
			curDMG++;
		} else {
			curDMG += 0.5f;
		}
	}
	return total;
}

const char* Corrosion::javaClassName() const {
	return kName;
}

bool Corrosion::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Corrosion::messageClass() const {
	static const messages::MessageClass kChain{kName, Buff::messageClass()};
	return &kChain;
}

// Java (:123-131): the Hero.Doom body.
void Corrosion::onDeath() {
	// Java: if (source == WandOfCorrosion.class)
	//             Badges.validateDeathFromFriendlyMagic();
	static constexpr const char* kWandOfCorrosion =
		"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfCorrosion";
	if (source != nullptr && std::strcmp(source->name, kWandOfCorrosion) == 0) {
		Badges::validateDeathFromFriendlyMagic();
	}

	Dungeon::fail(spd::findClass(javaClassName()));
	utils::GLog::n(messages::Messages::get(messageClass(), "ondeath"));
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Corrosion",
	Corrosion);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
