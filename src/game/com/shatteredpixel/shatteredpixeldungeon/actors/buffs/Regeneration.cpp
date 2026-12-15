// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Regeneration (SPN v4.0.3), implementation. Regeneration.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Regeneration.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Hunger.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/LockedFloor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Regeneration";

const char* const kHunger =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Hunger";
const char* const kLockedFloor =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.LockedFloor";

// Java's blind `(Hero) target` cast: with -fno-rtti the class-name seam is the
// only way to answer `instanceof Hero`, and a mismatch is Java's
// ClassCastException, kept loud instead of a blind downcast.
hero::Hero& requireHero(Char& ch) {
	hero::Hero* const hero = ch.asHero();
	if (hero == nullptr) {
		spd::throwJavaException(
			"ClassCastException",
			"Regeneration: target is %s, not a Hero (Java's (Hero) cast, "
			"Regeneration.java:55)",
			ch.javaClassName());
	}
	return *hero;
}

// Java: ((Hero) target).isStarving() (Hero.java:2130-2132):
//   return Buff.affect(this, Hunger.class).isStarving();
// Hero::isStarving is not ported yet; the port reproduces the body from the
// Hunger buff in hand. With no Hunger attached, affect() would attach a fresh
// one at level 0, which is not starving -- so false.
bool heroIsStarving(hero::Hero& h) {
	const spd::Ref<Buff> hunger = h.buff(kHunger);
	if (hunger == nullptr) {
		return false;
	}
	// buff(name) is an exact-class query, so the object really is a Hunger.
	return static_cast<Hunger*>(hunger.get())->isStarving();
}

}  // namespace

// Java's instance initializer (:35-41): "unlike other buffs, this one acts
// after the hero and takes priority against other effects".
Regeneration::Regeneration() {
	actPriority_ = Actor::HERO_PRIO - 1;
}

// Java (:46-108).
bool Regeneration::act() {
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Regeneration::act: target is null (Java NPE'd at target.isAlive, "
			"Regeneration.java:47)");
	}

	if (target->isAlive()) {

		// Java (:51-53): ChaoticCenser.averageTurnsUntilGas() != -1 attaches
		// its CenserGasTracker. ChaoticCenser is unported; with no trinket its
		// level is -1 and averageTurnsUntilGas() returns -1 (ChaoticCenser.
		// java), so the tracker is never attached and the branch is skipped.

		if (regenOn() && target->HP < regencap() &&
		    !heroIsStarving(requireHero(*target))) {

			// Java (:56-81): the Chalice of Blood / Spirit Form factor block,
			// guarded by target.buff(MagicImmune.class) == null. ChaliceOfBlood,
			// SpiritForm and Artifact.rechargeSpeedMultiplier's gear are
			// unported, so no chalice buff can exist and chaliceLevel stays -1:
			// exactly Java with no chalice equipped, and the `chaliceLevel != -1`
			// block below is skipped for the same reason.

			float delay = REGENERATION_DELAY;
			if (target->buff(kLockedFloor) == nullptr) {
				// Java: delay /= SaltCube.healthRegenMultiplier(); (:84).
				// SaltCube is unported; with no trinket its level -1 factor is
				// exactly 1f (SaltCube.java), so the quotient is unchanged.
				delay /= 1.0f;
			}

			partialRegen += 1.0f / delay;

			if (partialRegen >= 1.0f) {
				target->HP += static_cast<int32_t>(partialRegen);
				partialRegen -=
					static_cast<float>(static_cast<int32_t>(partialRegen));
				if (target->HP >= regencap()) {
					target->HP = regencap();
					requireHero(*target).resting = false;
				}
			}
		}

		spend(TICK);

	} else {

		diactivate();

	}

	return true;
}

// Java (:111-113).
int32_t Regeneration::regencap() {
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Regeneration::regencap: target is null (Java NPE'd at target.HT, "
			"Regeneration.java:116)");
	}
	return target->HT;
}

// Java (:115-121).
bool Regeneration::regenOn() {
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Regeneration::regenOn: Dungeon.hero is null (Java NPE'd at "
			"Dungeon.hero.buff, Regeneration.java:116)");
	}
	const spd::Ref<Buff> lockBuff = Dungeon::hero->buff(kLockedFloor);
	if (lockBuff != nullptr) {
		// buff(name) is an exact-class query, so the object is a LockedFloor.
		LockedFloor* const lock = static_cast<LockedFloor*>(lockBuff.get());
		if (!lock->regenOn()) {
			return false;
		}
	}
	return true;
}

// Java (:126-135): the key is written and read unconditionally.
void Regeneration::storeInBundle(spd::Bundle& bundle) const {
	Buff::storeInBundle(bundle);
	bundle.putFloat(PARTIAL_REGEN, partialRegen);
}

void Regeneration::restoreFromBundle(spd::Bundle& bundle) {
	Buff::restoreFromBundle(bundle);
	partialRegen = bundle.getFloat(PARTIAL_REGEN);
}

const char* Regeneration::javaClassName() const {
	return kName;
}

bool Regeneration::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Regeneration::messageClass() const {
	static const messages::MessageClass kChain{kName, Buff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Regeneration",
	Regeneration);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
