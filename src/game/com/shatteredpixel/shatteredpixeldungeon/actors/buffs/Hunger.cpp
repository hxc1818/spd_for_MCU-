// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Hunger (SPN v4.0.3), implementation. Hunger.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Hunger.h"

#include <cstring>
#include <string>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Shadows.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/WellFed.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Hunger";

// The buffs act() and affectHunger() consult by name.
const char* const kWellFed =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.WellFed";
const char* const kShadows =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Shadows";
// Java: target.buff(ScrollOfChallenge.ChallengeArena.class) (:69). The class is
// unported, so no instance can exist -- but the name test is exactly Java's
// skip condition and costs nothing.
const char* const kChallengeArena =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic."
	"ScrollOfChallenge$ChallengeArena";

// Java: private static final String LEVEL = "level"; (:46) /
// private static final String PARTIALDAMAGE = "partialDamage"; (:47).
const char* const LEVEL = "level";
const char* const PARTIAL_DAMAGE = "partialDamage";

// Linker anchors: Hunger names WellFed only through a dotted string (and one
// field read) and Shadows only through a dotted string, so a static archive
// would drop their TUs -- and their SPD_REGISTER_CLASS initializers -- unless
// some reference keeps them. The never-invoked thunks supply it; the volatile
// reads in act()/affectHunger() keep the thunks (GrippingTrap.cpp's rule).
spd::Ref<WellFed> (*volatile const kLinkWellFed)() = []() {
	return spd::makeRef<WellFed>();
};
spd::Ref<Shadows> (*volatile const kLinkShadows)() = []() {
	return spd::makeRef<Shadows>();
};

// Java's (int) cast on a float truncates toward zero; static_cast is the same.
int32_t truncate(float value) {
	return static_cast<int32_t>(value);
}

}  // namespace

// Java (:64-124).
bool Hunger::act() {
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Hunger::act: target is null (Java NPE'd at target.buff, "
			"Hunger.java:66)");
	}
	if (!Dungeon::level) {
		spd::throwJavaException(
			"NullPointerException",
			"Hunger::act: Dungeon.level is null (Java dereferenced "
			"Dungeon.level.locked, Hunger.java:66)");
	}
	(void)kLinkShadows;

	// Java also tests SPDSettings.intro() (:68). SPDSettings is only a
	// quickslot seam in this build and has no intro flag; there is no intro
	// to suppress, so the term is false.
	if (Dungeon::level->locked || target->buff(kWellFed) != nullptr ||
	    target->buff(kChallengeArena) != nullptr) {
		spend(TICK);
		return true;
	}

	if (target->isAlive() && target->asHero() != nullptr) {
		hero::Hero* const hero = target->asHero();

		if (isStarving()) {
			partialDamage += static_cast<float>(target->HT) / 1000.0f;
			if (partialDamage > 1.0f) {
				target->damage(truncate(partialDamage), *this);
				partialDamage -= static_cast<float>(truncate(partialDamage));
			}
		} else {
			float hungerDelay = 1.0f;
			if (target->buff(kShadows) != nullptr) {
				hungerDelay *= 1.5f;
			}
			// Java: hungerDelay /= SaltCube.hungerGainMultiplier(); (:93).
			// SaltCube is unported; with no trinket its level -1 factor is
			// exactly 1f (SaltCube.java), so the quotient is unchanged.
			hungerDelay /= 1.0f;

			float newLevel = level + (1.0f / hungerDelay);
			if (newLevel >= STARVING) {
				// Java: GLog.n(Messages.get(this, "onstarving")) -- GLog is
				// unported (message only).
				hero->damage(1, *this);
				hero->interrupt();
				newLevel = STARVING;
			} else if (newLevel >= HUNGRY && level < HUNGRY) {
				// Java: GLog.w(...) and the Adventurer's Guide popup
				// (GameScene.flashForDocument) -- both unported.
			}
			level = newLevel;
		}

		spend(TICK);

	} else {
		diactivate();
	}

	return true;
}

// Java (:128-130).
void Hunger::satisfy(float energy) {
	affectHunger(energy, false);
}

// Java (:132-134).
void Hunger::affectHunger(float energy) {
	affectHunger(energy, false);
}

// Java (:136-167).
void Hunger::affectHunger(float energy, bool overrideLimits) {
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Hunger::affectHunger: target is null (Java NPE'd at target.buff, "
			"Hunger.java:138)");
	}
	(void)kLinkWellFed;

	if (energy < 0.0f) {
		const spd::Ref<Buff> wellFed = target->buff(kWellFed);
		if (wellFed != nullptr) {
			// Java: target.buff(WellFed.class).left += energy; -- the compound
			// assignment narrows back to int, so the sum is truncated.
			WellFed* const fed = static_cast<WellFed*>(wellFed.get());
			fed->left = truncate(static_cast<float>(fed->left) + energy);
			// Java: BuffIndicator.refreshHero(); -- the HUD instance is
			// unported (BuffIndicator.h is constants only).
			return;
		}
	}

	const float oldLevel = level;

	level -= energy;
	if (level < 0.0f && !overrideLimits) {
		level = 0.0f;
	} else if (level > STARVING) {
		const float excess = level - STARVING;
		level = STARVING;
		partialDamage +=
			excess * (static_cast<float>(target->HT) / 1000.0f);
		if (partialDamage > 1.0f) {
			target->damage(truncate(partialDamage), *this);
			partialDamage -= static_cast<float>(truncate(partialDamage));
		}
	}

	if (oldLevel < HUNGRY && level >= HUNGRY) {
		// Java: GLog.w(Messages.get(this, "onhungry")); -- unported.
	} else if (oldLevel < STARVING && level >= STARVING) {
		// Java: GLog.n(Messages.get(this, "onstarving")); -- unported.
		target->damage(1, *this);
	}

	// Java: BuffIndicator.refreshHero(); -- unported.
}

// Java (:169-171).
bool Hunger::isStarving() {
	return level >= STARVING;
}

// Java (:173-176): (int)Math.ceil(level).
int32_t Hunger::hunger() {
	return static_cast<int32_t>(spd::Math::ceil(static_cast<double>(level)));
}

// Java (:178-187).
int32_t Hunger::icon() {
	if (level < HUNGRY) {
		return ui::BuffIndicator::NONE;
	} else if (level < STARVING) {
		return ui::BuffIndicator::HUNGER;
	} else {
		return ui::BuffIndicator::STARVATION;
	}
}

// Java (:189-196).
spd::String Hunger::name() {
	if (level < STARVING) {
		return messages::Messages::get(messageClass(), "hungry");
	} else {
		return messages::Messages::get(messageClass(), "starving");
	}
}

// Java (:198-210).
spd::String Hunger::desc() {
	spd::String result;
	if (level < STARVING) {
		result = messages::Messages::get(messageClass(),
		                                 "desc_intro_hungry");
	} else {
		result = messages::Messages::get(messageClass(),
		                                 "desc_intro_starving");
	}
	result = result + messages::Messages::get(messageClass(), "desc");
	return result;
}

// Java (:212-219): Hunger implements Hero.Doom, and Doom is unported. The
// body needs Badges.validateDeathFromHunger, Dungeon.fail and GLog.n, so it
// refuses loudly (the Burning::onDeath rule).
void Hunger::onDeath() {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"Hunger::onDeath: Hero.Doom is not ported, and the body needs "
		"Badges.validateDeathFromHunger, Dungeon.fail and GLog.n "
		"(Hunger.java:214-217)");
}

// Java (:50-61): both keys are written and read unconditionally.
void Hunger::storeInBundle(spd::Bundle& bundle) const {
	Buff::storeInBundle(bundle);
	bundle.putFloat(LEVEL, level);
	bundle.putFloat(PARTIAL_DAMAGE, partialDamage);
}

void Hunger::restoreFromBundle(spd::Bundle& bundle) {
	Buff::restoreFromBundle(bundle);
	level = bundle.getFloat(LEVEL);
	partialDamage = bundle.getFloat(PARTIAL_DAMAGE);
}

const char* Hunger::javaClassName() const {
	return kName;
}

bool Hunger::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Hunger::messageClass() const {
	static const messages::MessageClass kChain{kName, Buff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Hunger", Hunger);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
