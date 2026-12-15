// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.traps.
// PoisonDartTrap (SPN v4.0.3), implementation. PoisonDartTrap.h owns the
// scope and the guard notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/PoisonDartTrap.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Poison.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace traps {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.PoisonDartTrap";
const char* const kPoison =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Poison";
const char* const kHazardAssistTracker =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.Trap$"
	"HazardAssistTracker";

// Loud refusal for a dependency that has no port yet (Trap.cpp's policy).
[[noreturn]] void unportedMethod(const char* method, const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not implemented yet: it needs %s, which is not ported", method,
		dependency);
}

// Java dereferences Dungeon.level directly (viewDistance, trueDistance,
// heroFOV): a null level is its NullPointerException.
Level& requireLevel(const char* where) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Java indexes the boolean[] heroFOV unchecked; out of range is
// ArrayIndexOutOfBoundsException, never undefined behaviour.
bool heroFovAt(Level& level, int cell, const char* where) {
	if (cell < 0 ||
	    static_cast<size_t>(cell) >= level.heroFOV.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"%s: heroFOV[%d], length %d", where, cell,
			static_cast<int>(level.heroFOV.size()));
	}
	return level.heroFOV[static_cast<size_t>(cell)] != 0;
}

// Java's enhanced `for (Char ch : Actor.chars())` casts every element;
// chars() only ever holds Chars, so a non-Char is a port wiring bug.
actors::Char* asChar(const spd::Ref<actors::Actor>& actor,
                     const char* where) {
	actors::Char* const ch = actor->asChar();
	if (ch == nullptr) {
		spd::throwJavaException(
			"ClassCastException",
			"%s: Actor.chars() held a non-Char actor", where);
	}
	return ch;
}

// Java: `ch instanceof Mob`. Hero and Mob are the only direct Char
// subclasses in the Java tree and Hero has none, so on a non-null Char this
// is exactly "not a Hero" -- Char::asHero() is the port's hierarchy seam.
bool isMob(actors::Char& ch) {
	return ch.asHero() == nullptr;
}

// Java: `ch == Dungeon.hero`. asHero() is the -fno-rtti identity question;
// a null Dungeon.hero is Java's null reference and never equal.
bool isDungeonHero(actors::Char& ch) {
	actors::hero::Hero* const hero = ch.asHero();
	return hero != nullptr && Dungeon::hero.get() == hero;
}

// Buff::affect/prolong take a Ref<Char> because Char is Ref-owned. A Char
// without a shared owner cannot yield one (shared_from_this would hit
// bad_weak_ptr and terminate), so refuse first -- the Guard.cpp convention.
// The returned Ref also pins the target across damage, like Java's local
// variable kept the object alive.
spd::Ref<actors::Char> refOf(actors::Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"PoisonDartTrap::activate: %s has no shared owner, so Buff and "
			"damage cannot take a Ref<Char>",
			ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

// Java's instance initializer (:43-49).
PoisonDartTrap::PoisonDartTrap() {
	color = GREEN;
	shape = CROSSHAIR;

	canBeHidden = false;
	avoidsClosedSpaces = true;
}

// Java: protected int poisonAmount() (:51-53)
int PoisonDartTrap::poisonAmount() {
	// Java: 9 + Math.round(2*scalingDepth() / 3f). The int product is
	// divided by a float, so the division is float, exactly like Java.
	return 9 + spd::Math::round(
	               static_cast<float>(2 * scalingDepth()) / 3.0f);
}

// Java: protected boolean canTarget( Char ch ) (:55-57)
bool PoisonDartTrap::canTarget(actors::Char& ch) {
	(void)ch;
	return true;
}

// Java: @Override public void activate() (:59-147)
void PoisonDartTrap::activate() {
	Level& level = requireLevel("PoisonDartTrap::activate");

	// Java: the anonymous Actor's act() starts by removing itself; with the
	// inline redesign (see the header) there is nothing to remove.
	//
	// Java: Char target = Actor.findChar(pos); (:63)
	actors::Char* target = actors::Actor::findChar(pos);

	// Java: if (target != null && !canTarget(target)) target = null;
	// (:65-67)
	if (target != nullptr && !canTarget(*target)) {
		target = nullptr;
	}

	// Java: float range = Math.max(6, Dungeon.level.viewDistance) + 0.5f;
	// (:72). The cast pins the int overload: int32_t is not `int` on every
	// target (it is `long` on 32-bit ARM), and max(int, long) is ambiguous.
	const float range =
		static_cast<float>(
			spd::Math::max(6, static_cast<int>(level.viewDistance))) +
		0.5f;

	// Java: if (target == null) { ...find the closest char... } (:73-98)
	if (target == nullptr) {
		// Java: float closestDist = Float.MAX_VALUE;
		float closestDist = spd::Float::MAX_VALUE;

		// Java: for (Char ch : Actor.chars())
		for (const spd::Ref<actors::Actor>& actorRef :
		     actors::Actor::chars()) {
			actors::Char* const ch =
				asChar(actorRef, "PoisonDartTrap::activate");

			if (!ch->isAlive()) {
				continue;
			}

			// Java: float curDist =
			//     Dungeon.level.trueDistance(pos, ch.pos);
			float curDist = level.trueDistance(pos, ch->pos);
			// Java: invis targets are considered to be at max range.
			if (ch->invisible > 0) {
				curDist = spd::Math::max(curDist, range);
			}

			// Java: Ballistica bolt = new Ballistica(pos, ch.pos,
			//                                       Ballistica.PROJECTILE);
			const mechanics::Ballistica bolt(
				pos, ch->pos, mechanics::Ballistica::PROJECTILE);

			// Java: if (canTarget(ch) && bolt.collisionPos == ch.pos
			//           && (curDist < closestDist
			//               || (curDist == closestDist
			//                   && target instanceof Hero)))
			if (canTarget(*ch) && bolt.collisionPos.has_value() &&
			    *bolt.collisionPos == ch->pos &&
			    (curDist < closestDist ||
			     (curDist == closestDist && target != nullptr &&
			      target->asHero() != nullptr))) {
				target = ch;
				closestDist = curDist;
			}
		}

		// Java: if (closestDist > range) target = null; (:95-97)
		if (closestDist > range) {
			target = nullptr;
		}
	}

	// Java: if (target != null) { ... } else { return true; } (:100)
	if (target == nullptr) {
		return;
	}

	// Java: if (target instanceof Mob)
	//           Buff.prolong(target, Trap.HazardAssistTracker.class,
	//                        HazardAssistTracker.DURATION); (:101-103)
	const spd::Ref<actors::Char> targetRef = refOf(*target);
	if (isMob(*target)) {
		actors::buffs::Buff::prolong<Trap::HazardAssistTracker>(
			targetRef, kHazardAssistTracker,
			Trap::HazardAssistTracker::DURATION);
	}

	// Java: if (Dungeon.level.heroFOV[pos]
	//           || Dungeon.level.heroFOV[target.pos]) { ...missile... }
	//         else { ...direct damage... } (:104-120)
	const bool inFov =
		heroFovAt(level, pos, "PoisonDartTrap::activate") ||
		heroFovAt(level, targetRef->pos, "PoisonDartTrap::activate");

	// Both Java branches apply the same damage; the missile branch does it
	// in the animation callback, which the headless port applies at once.
	// Java: int dmg = Random.NormalIntRange(4, 8) - finalTarget.drRoll();
	// Both calls draw from Random and C++ does not order the operands of
	// `-`, while Java evaluates left to right -- hoisted like Rat::drRoll.
	const int32_t dartRoll =
		spd::game::com::watabou::utils::Random::NormalIntRange(4, 8);
	const int32_t drRoll = targetRef->drRoll();
	const int32_t dmg = dartRoll - drRoll;

	// Java: finalTarget.damage(dmg, PoisonDartTrap.this);
	targetRef->damage(dmg, actors::Char::DamageSource(kName));

	if (inFov) {
		// Java: if (finalTarget == Dungeon.hero) {
		//           if (Dungeon.depth == 10) {
		//               Statistics.qualifiedForBossChallengeBadge = false;
		//               Statistics.bossScores[1] -= 100;
		//           }
		//           if (!finalTarget.isAlive()) {
		//               Dungeon.fail(PoisonDartTrap.this);
		//               GLog.n(Messages.get(PoisonDartTrap.class, "ondeath"));
		//               if (reclaimed) Badges.validateDeathFromFriendlyMagic();
		//           }
		//       } (:102-110)
		if (isDungeonHero(*targetRef)) {
			if (Dungeon::depth == 10) {
				Statistics::qualifiedForBossChallengeBadge = false;
				// Java indexes int[5] unchecked.
				if (Statistics::bossScores.size() <= 1) {
					spd::throwJavaException(
						"ArrayIndexOutOfBoundsException",
						"PoisonDartTrap::activate: bossScores length %d",
						static_cast<int>(
							Statistics::bossScores.size()));
				}
				Statistics::bossScores[1] -= 100;
			}
			if (!targetRef->isAlive()) {
				unportedMethod("PoisonDartTrap::activate(hero death)",
				               "Dungeon.fail, GLog and Badges");
			}
		}
	}

	// Java: Buff.affect(finalTarget, Poison.class).set(poisonAmount());
	// (both branches, :113/:119)
	// No link anchor is needed for Poison: set() is an out-of-line Poison
	// symbol, so this TU already pulls Poison.cpp.obj (and its registration)
	// into the link.
	actors::buffs::Buff::affect<actors::buffs::Poison>(targetRef, kPoison)
		->set(static_cast<float>(poisonAmount()));
}

const char* PoisonDartTrap::javaClassName() const {
	return kName;
}

bool PoisonDartTrap::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Trap::isInstanceOf(javaClassName);
}

const messages::MessageClass* PoisonDartTrap::messageClass() const {
	static const messages::MessageClass kChain{kName, Trap::messageClass()};
	return &kChain;
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.PoisonDartTrap",
	PoisonDartTrap);

}  // namespace

}  // namespace traps
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
