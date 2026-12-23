// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.traps.
// DisintegrationTrap (SPN v4.0.3), implementation. DisintegrationTrap.h owns
// the scope and the guard notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/DisintegrationTrap.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.DisintegrationTrap";
const char* const kHazardAssistTracker =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.Trap$"
	"HazardAssistTracker";

// Java dereferences Dungeon.level directly (viewDistance, trueDistance,
// heaps, heroFOV): a null level is its NullPointerException.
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
	if (cell < 0 || static_cast<size_t>(cell) >= level.heroFOV.size()) {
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

// Buff::prolong takes a Ref<Char> because Char is Ref-owned. A Char without
// a shared owner cannot yield one (shared_from_this would hit bad_weak_ptr
// and terminate), so refuse first -- the Guard.cpp convention. The returned
// Ref also pins the target across damage, like Java's local variable kept the
// object alive.
spd::Ref<actors::Char> refOf(actors::Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"DisintegrationTrap::activate: %s has no shared owner, so Buff "
			"and damage cannot take a Ref<Char>",
			ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

// Java's instance initializer (:44-50).
DisintegrationTrap::DisintegrationTrap() {
	color = VIOLET;
	shape = CROSSHAIR;

	canBeHidden = false;
	avoidsClosedSpaces = true;
}

// Java: @Override public void activate() (:52-103)
void DisintegrationTrap::activate() {
	Level& level = requireLevel("DisintegrationTrap::activate");

	// Java: Char target = Actor.findChar(pos); (:54)
	actors::Char* target = actors::Actor::findChar(pos);

	// Java: find the closest char that can be aimed at (:56-77)
	// can't target beyond view distance, with a min of 6 (torch range)
	// add 0.5 for better consistency with vision radius shape
	//
	// Java: float range = Math.max(6, Dungeon.level.viewDistance)+0.5f;
	// The cast pins the int overload: int32_t is not `int` on every target
	// (it is `long` on 32-bit ARM), and max(int, long) is ambiguous.
	const float range =
		static_cast<float>(
			spd::Math::max(6, static_cast<int>(level.viewDistance))) +
		0.5f;

	if (target == nullptr) {
		// Java: float closestDist = Float.MAX_VALUE;
		float closestDist = spd::Float::MAX_VALUE;

		// Java: for (Char ch : Actor.chars())
		for (const spd::Ref<actors::Actor>& actorRef :
		     actors::Actor::chars()) {
			actors::Char* const ch =
				asChar(actorRef, "DisintegrationTrap::activate");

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

		// Java: if (closestDist > range) target = null; (:74-76)
		if (closestDist > range) {
			target = nullptr;
		}
	}

	// Java: Heap heap = Dungeon.level.heaps.get(pos);
	//       if (heap != null) heap.explode(); (:79-80)
	const spd::Ref<items::Heap> heap = level.heaps.get(pos);
	if (heap != nullptr) {
		heap->explode();
	}

	// Java: if (target != null) { ... } (:82-101)
	if (target == nullptr) {
		return;
	}

	const spd::Ref<actors::Char> targetRef = refOf(*target);

	// Java: if (target instanceof Mob)
	//           Buff.prolong(target, Trap.HazardAssistTracker.class,
	//                        HazardAssistTracker.DURATION); (:83-85)
	if (isMob(*target)) {
		actors::buffs::Buff::prolong<Trap::HazardAssistTracker>(
			targetRef, kHazardAssistTracker,
			Trap::HazardAssistTracker::DURATION);
	}

	// Java: if (Dungeon.level.heroFOV[pos]
	//           || Dungeon.level.heroFOV[target.pos]) { ...beam... }
	// (:86-90) -- the beam and both RAY sounds are VFX/audio only. The reads
	// themselves are still Java's unchecked array accesses, so they stay.
	(void)(heroFovAt(level, pos, "DisintegrationTrap::activate") ||
	       heroFovAt(level, targetRef->pos, "DisintegrationTrap::activate"));

	// Java: target.damage( Random.NormalIntRange(30, 50) + scalingDepth(),
	//                      this ); (:91)
	const int32_t damage =
		spd::game::com::watabou::utils::Random::NormalIntRange(30, 50) +
		scalingDepth();
	targetRef->damage(damage, actors::Char::DamageSource(kName));

	// Java: if (target == Dungeon.hero) {
	//           Hero hero = (Hero)target;
	//           if (!hero.isAlive()) {
	//               Badges.validateDeathFromGrimOrDisintTrap();
	//               Dungeon.fail( this );
	//               GLog.n( Messages.get(this, "ondeath") );
	//               if (reclaimed) Badges.validateDeathFromFriendlyMagic();
	//           }
	//       } (:92-100)
	if (isDungeonHero(*targetRef) && !targetRef->isAlive()) {
		Badges::validateDeathFromGrimOrDisintTrap();
		Dungeon::fail(spd::findClass(javaClassName()));
		utils::GLog::n(messages::Messages::get(messageClass(), "ondeath"));
		if (reclaimed) {
			Badges::validateDeathFromFriendlyMagic();
		}
	}
}

const char* DisintegrationTrap::javaClassName() const {
	return kName;
}

bool DisintegrationTrap::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Trap::isInstanceOf(javaClassName);
}

const messages::MessageClass* DisintegrationTrap::messageClass() const {
	static const messages::MessageClass kChain{kName, Trap::messageClass()};
	return &kChain;
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.DisintegrationTrap",
	DisintegrationTrap);

}  // namespace

}  // namespace traps
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
