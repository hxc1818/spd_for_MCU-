// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Paralysis (SPN v4.0.3), implementation. Paralysis.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Paralysis.h"

#include <cmath>
#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

namespace {

using Random = spd::game::com::watabou::utils::Random;

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Paralysis";
// The JVM binary name of the static nested class: '$', not '.'.
const char* const kResistName = "com.shatteredpixel.shatteredpixeldungeon."
                                "actors.buffs.Paralysis$ParalysisResist";

}  // namespace

// Java's instance initializer (:38-41).
Paralysis::Paralysis() {
	type = buffType::NEGATIVE;
	announced = true;
}

// Java (:43-51): count this paralysis on the char after a successful attach.
bool Paralysis::attachTo(Char& target) {
	if (!FlavourBuff::attachTo(target)) {
		return false;
	}
	target.paralysed++;
	return true;
}

// Java (:53-67). The resist buff is affected (reused or appended) by exact
// class, the two random draws are Java's float-free int ranges, and the
// status text is a sprite call that refuses when a sprite exists.
void Paralysis::processDamage(int32_t damage) {
	if (target == nullptr) {
		return;
	}

	spd::Ref<Buff> resist = target->buff(kResistName);
	if (resist == nullptr) {
		resist = Buff::affect<ParalysisResist>(target->shared_from_this(),
		                                       kResistName);
	}
	ParalysisResist* const r = static_cast<ParalysisResist*>(resist.get());
	r->damage += damage;

	// Java evaluates the operands left to right; sequence the draws.
	const int32_t damageRoll = Random::NormalIntRange(0, r->damage);
	const int32_t hpRoll = Random::NormalIntRange(0, target->HP);
	if (damageRoll >= hpRoll) {
		if (!Dungeon::level) {
			spd::throwJavaException(
				"NullPointerException",
				"Paralysis::processDamage: Dungeon.level is null (Java "
				"dereferenced Dungeon.level.heroFOV, Paralysis.java:61)");
		}
		if (target->pos < 0 || target->pos >= Dungeon::level->length()) {
			spd::throwJavaException(
				"ArrayIndexOutOfBoundsException",
				"Paralysis::processDamage: target pos %d outside the level "
				"(length %d; Java threw at Paralysis.java:61)",
				target->pos, Dungeon::level->length());
		}
		if (Dungeon::level->heroFOV[static_cast<size_t>(target->pos)]) {
			if (target->sprite != nullptr) {
				spd::throwJavaException(
					"UnsupportedOperationException",
					"Paralysis::processDamage: com.shatteredpixel."
					"shatteredpixeldungeon.sprites.CharSprite is not ported "
					"(Java: sprite.showStatus(NEUTRAL, ...), "
					"Paralysis.java:62)");
			}
		}
		r->processJustResisted();
		detach();
	}
}

// Java (:69-74): super first, then release one paralysis count.
void Paralysis::detach() {
	FlavourBuff::detach();
	if (target != nullptr && target->paralysed > 0) {
		target->paralysed--;
	}
}

// Java (:76-79).
int32_t Paralysis::icon() {
	return ui::BuffIndicator::PARALYSIS;
}

// Java (:81-84).
float Paralysis::iconFadePercent() {
	return Math::max(0.0f, (DURATION - visualcooldown()) / DURATION);
}

// Java (:86-90): sprite add/remove PARALYSED. CharSprite is unported; with
// the headless null sprite nothing visual can happen (Java would NPE), and a
// real sprite refuses loudly -- the same guard Char::move uses.
void Paralysis::fx(bool on) {
	if (target == nullptr || target->sprite == nullptr) {
		return;
	}
	if (on || target->paralysed <= 1) {
		spd::throwJavaException(
			"UnsupportedOperationException",
			"Paralysis::fx(%s): com.shatteredpixel.shatteredpixeldungeon."
			"sprites.CharSprite is not ported (Java: sprite.%s(State."
			"PARALYSED), Paralysis.java:88-89)",
			on ? "true" : "false", on ? "add" : "remove");
	}
}

const char* Paralysis::javaClassName() const {
	return kName;
}

bool Paralysis::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Paralysis::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                            FlavourBuff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// Paralysis$ParalysisResist (:92-154).
// ---------------------------------------------------------------------------

// Java's instance initializer (:94-96).
Paralysis::ParalysisResist::ParalysisResist() {
	type = buffType::POSITIVE;
}

// Java (:98-107): target's priority + 1, so it acts right after it. The
// no-target branch returns the FIELD (Java `actPriority`), not a recursive
// call.
int32_t Paralysis::ParalysisResist::actPriority() const {
	if (target != nullptr) {
		return target->actPriority() + 1;
	}
	return actPriority_;
}

// Java (:112-121).
bool Paralysis::ParalysisResist::act() {
	justResisted = false;
	if (target->buff(kName) == nullptr) {
		// Java: damage -= Math.ceil(damage / 10f); -- float division widened
		// to double for ceil, then the compound assignment truncates to int.
		const double ceilTenth = std::ceil(
			static_cast<double>(static_cast<float>(damage) / 10.0f));
		damage = Math::toInt(static_cast<double>(damage) - ceilTenth);
		if (damage <= 0) {
			detach();
		}
	}
	spend(TICK);
	return true;
}

// Java (:123-127).
void Paralysis::ParalysisResist::processJustResisted() {
	justResisted = true;
	spend(static_cast<float>(target->cooldown()) - cooldown());
}

// Java (:129-136): a fresh set every call.
spd::ArrayList<spd::String> Paralysis::ParalysisResist::immunities() const {
	spd::ArrayList<spd::String> result;
	if (justResisted) {
		result.add(spd::String(kName));
	}
	return result;
}

// Java (:138-153).
void Paralysis::ParalysisResist::storeInBundle(spd::Bundle& bundle) const {
	Buff::storeInBundle(bundle);
	bundle.putInt("damage", damage);
	bundle.putBool("just_resisted", justResisted);
}

void Paralysis::ParalysisResist::restoreFromBundle(spd::Bundle& bundle) {
	Buff::restoreFromBundle(bundle);
	damage = bundle.getInt("damage");
	justResisted = bundle.getBoolean("just_resisted");
}

const char* Paralysis::ParalysisResist::javaClassName() const {
	return kResistName;
}

bool Paralysis::ParalysisResist::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kResistName) == 0 ||
	       Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Paralysis::ParalysisResist::messageClass() const {
	static const messages::MessageClass kChain{kResistName,
	                                            Buff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Paralysis",
	Paralysis);
const bool kResistRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Paralysis$ParalysisResist",
	Paralysis::ParalysisResist);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
