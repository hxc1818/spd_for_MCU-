// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.traps.
// WornDartTrap (SPN v4.0.3), implementation. WornDartTrap.h owns the scope
// and the guard notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/WornDartTrap.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.WornDartTrap";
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
			"WornDartTrap::activate: %s has no shared owner, so Buff and "
			"damage cannot take a Ref<Char>",
			ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

// Java's instance initializer (:42-48).
WornDartTrap::WornDartTrap() {
	color = GREY;
	shape = CROSSHAIR;

	canBeHidden = false;
	avoidsClosedSpaces = true;
}

// Java: @Override public void activate() (:50-124)
void WornDartTrap::activate() {
	Level& level = requireLevel("WornDartTrap::activate");

	// Java: the anonymous Actor's act() starts by removing itself; with the
	// inline redesign (see the header) there is nothing to remove.
	//
	// Java: Char target = Actor.findChar(pos); (:55)
	actors::Char* target = actors::Actor::findChar(pos);

	// Java: float range = Math.max(6, Dungeon.level.viewDistance) + 0.5f;
	// (:60). The cast pins the int overload: int32_t is not `int` on every
	// target (it is `long` on 32-bit ARM), and max(int, long) is ambiguous.
	const float range =
		static_cast<float>(
			spd::Math::max(6, static_cast<int>(level.viewDistance))) +
		0.5f;

	// Java: if (target == null) { ...find the closest char... } (:61-86)
	if (target == nullptr) {
		// Java: float closestDist = Float.MAX_VALUE;
		float closestDist = spd::Float::MAX_VALUE;

		// Java: for (Char ch : Actor.chars())
		for (const spd::Ref<actors::Actor>& actorRef :
		     actors::Actor::chars()) {
			actors::Char* const ch =
				asChar(actorRef, "WornDartTrap::activate");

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

			// Java: if (bolt.collisionPos == ch.pos
			//           && (curDist < closestDist
			//               || (curDist == closestDist
			//                   && target instanceof Hero)))
			if (bolt.collisionPos.has_value() &&
			    *bolt.collisionPos == ch->pos &&
			    (curDist < closestDist ||
			     (curDist == closestDist && target != nullptr &&
			      target->asHero() != nullptr))) {
				target = ch;
				closestDist = curDist;
			}
		}

		// Java: if (closestDist > range) target = null; (:83-85)
		if (closestDist > range) {
			target = nullptr;
		}
	}

	// Java: if (target != null) { ... } else { return true; } (:88)
	if (target == nullptr) {
		return;
	}

	// Java: if (target instanceof Mob)
	//           Buff.prolong(target, Trap.HazardAssistTracker.class,
	//                        HazardAssistTracker.DURATION); (:89-91)
	const spd::Ref<actors::Char> targetRef = refOf(*target);
	if (isMob(*target)) {
		actors::buffs::Buff::prolong<Trap::HazardAssistTracker>(
			targetRef, kHazardAssistTracker,
			Trap::HazardAssistTracker::DURATION);
	}

	// Java: if (Dungeon.level.heroFOV[pos]
	//           || Dungeon.level.heroFOV[target.pos]) { ...missile... }
	//         else { ...direct damage... } (:92-108)
	const bool inFov =
		heroFovAt(level, pos, "WornDartTrap::activate") ||
		heroFovAt(level, targetRef->pos, "WornDartTrap::activate");

	// Both Java branches apply the same damage; the missile branch does it
	// in the animation callback, which the headless port applies at once.
	// Java: int dmg = Random.NormalIntRange(4, 8) - finalTarget.drRoll();
	// Both calls draw from Random and C++ does not order the operands of
	// `-`, while Java evaluates left to right -- hoisted like Rat::drRoll.
	const int32_t dartRoll =
		spd::game::com::watabou::utils::Random::NormalIntRange(4, 8);
	const int32_t drRoll = targetRef->drRoll();
	const int32_t dmg = dartRoll - drRoll;

	// Java: finalTarget.damage(dmg, WornDartTrap.this);
	targetRef->damage(dmg, actors::Char::DamageSource(kName));

	if (inFov) {
		// Java: if (finalTarget == Dungeon.hero && !finalTarget.isAlive()) {
		//           Dungeon.fail(WornDartTrap.this);
		//           GLog.n(Messages.get(WornDartTrap.class, "ondeath"));
		//           if (reclaimed) Badges.validateDeathFromFriendlyMagic();
		//       } (:88-93)
		if (isDungeonHero(*targetRef) && !targetRef->isAlive()) {
			unportedMethod("WornDartTrap::activate(hero death)",
			               "Dungeon.fail, GLog and Badges");
		}
	}
}

const char* WornDartTrap::javaClassName() const {
	return kName;
}

bool WornDartTrap::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Trap::isInstanceOf(javaClassName);
}

const messages::MessageClass* WornDartTrap::messageClass() const {
	static const messages::MessageClass kChain{kName, Trap::messageClass()};
	return &kChain;
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.WornDartTrap",
	WornDartTrap);

}  // namespace

}  // namespace traps
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
