// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Corruption (SPN v4.0.3), implementation. Corruption.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Corruption.h"

#include <cstring>

#include "compat/java_math.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Corruption";
const char* const kSoulMark =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.SoulMark";

}  // namespace

// Java's instance initializer (:36-39).
Corruption::Corruption() {
	type = buffType::NEGATIVE;
	announced = true;
}

// Java (:38-47): heal to full, then strip the negative buffs (SoulMark
// excepted). The status line is sprite-only.
void Corruption::corruptionHeal(Char& target) {
	target.HP = target.HT;
	for (const spd::Ref<Buff>& buff : target.buffs()) {
		if (buff->type == buffType::NEGATIVE &&
		    !buff->isInstanceOf(kSoulMark)) {
			buff->detach();
		}
	}
}

// Java (:49-56).
bool Corruption::attachTo(Char& target) {
	if (AllyBuff::attachTo(target)) {
		target.needsIncomingDOTUpdate = true;
		return true;
	}
	return false;
}

// Java (:58-68).
bool Corruption::act() {
	partialDamage += static_cast<float>(target->HT) / 100.0f;

	const int32_t damage = spd::Math::toInt(partialDamage);
	partialDamage -= static_cast<float>(damage);

	if (damage > 0) {
		target->damage(damage, *this);
	}

	spend(TICK);
	return true;
}

// Java (:70-75) -- CharSprite-only; refuse when a sprite exists.
void Corruption::fx(bool on) {
	if (target == nullptr || target->sprite == nullptr) {
		return;
	}
	if (on) {
		target->sprite->add(sprites::CharSprite::State::DARKENED);
	} else {
		target->sprite->remove(sprites::CharSprite::State::DARKENED);
	}
}

// Java (:77-80).
int32_t Corruption::icon() {
	return ui::BuffIndicator::CORRUPT;
}

// Java (:88-91).
int32_t Corruption::totalIncomingDMG() {
	return target->HT;
}

// Java (:93-104): stored as float, read back with getInt -- Java's own quirk.
void Corruption::storeInBundle(spd::Bundle& bundle) const {
	AllyBuff::storeInBundle(bundle);
	bundle.putFloat(PARTIAL_DAMAGE, partialDamage);
}

void Corruption::restoreFromBundle(spd::Bundle& bundle) {
	AllyBuff::restoreFromBundle(bundle);
	partialDamage = static_cast<float>(bundle.getInt(PARTIAL_DAMAGE));
}

const char* Corruption::javaClassName() const {
	return kName;
}

bool Corruption::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       AllyBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Corruption::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                            AllyBuff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Corruption",
	Corruption);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
