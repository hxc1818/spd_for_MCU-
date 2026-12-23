// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.traps.
// GrimTrap (SPN v4.0.3), implementation. GrimTrap.h owns the scope and the
// guard notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/GrimTrap.h"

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
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace traps {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.GrimTrap";
const char* const kHazardAssistTracker =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.Trap$"
	"HazardAssistTracker";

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

// Buff::prolong takes a Ref<Char> because Char is Ref-owned. A Char without a
// shared owner cannot yield one (shared_from_this would hit bad_weak_ptr and
// terminate), so refuse first -- the Guard.cpp convention. The returned Ref
// also pins the target across damage, like Java's `finalTarget`.
spd::Ref<actors::Char> refOf(actors::Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"GrimTrap::activate: %s has no shared owner, so Buff and damage "
			"cannot take a Ref<Char>",
			ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

// Java's instance initializer (:44-50).
GrimTrap::GrimTrap() {
	color = GREY;
	shape = LARGE_DOT;

	canBeHidden = false;
	avoidsClosedSpaces = true;
}

// Java: @Override public void activate() (:52-141)
//
// The anonymous Actor's act() body is run inline: see the header's INLINE,
// NOT SCHEDULED note.
void GrimTrap::activate() {
	Level& level = requireLevel("GrimTrap::activate");

	// Java: Char target = Actor.findChar(pos); (:65)
	actors::Char* target = actors::Actor::findChar(pos);

	// Java: float range = Math.max(6, Dungeon.level.viewDistance)+0.5f;
	// (:70). The cast pins the int overload: int32_t is not `int` on every
	// target (it is `long` on 32-bit ARM), and max(int, long) is ambiguous.
	const float range =
		static_cast<float>(
			spd::Math::max(6, static_cast<int>(level.viewDistance))) +
		0.5f;

	if (target == nullptr) {
		// Java: float closestDist = Float.MAX_VALUE;
		float closestDist = spd::Float::MAX_VALUE;

		// Java: for (Char ch : Actor.chars()) (:73)
		for (const spd::Ref<actors::Actor>& actorRef :
		     actors::Actor::chars()) {
			actors::Char* const ch = asChar(actorRef, "GrimTrap::activate");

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

		// Java: if (closestDist > range) target = null; (:85-87)
		if (closestDist > range) {
			target = nullptr;
		}
	}

	if (target == nullptr) {
		// Java: CellEmitter.get(pos).burst(ShadowParticle.UP, 10);
		//       Sample.INSTANCE.play(Assets.Sounds.BURNING); (:134-135) --
		// VFX/audio only, no headless state.
		return;
	}

	const spd::Ref<actors::Char> targetRef = refOf(*target);

	// Java: if (target instanceof Mob)
	//           Buff.prolong(target, Trap.HazardAssistTracker.class,
	//                        HazardAssistTracker.DURATION); (:91-93)
	if (isMob(*targetRef)) {
		actors::buffs::Buff::prolong<Trap::HazardAssistTracker>(
			targetRef, kHazardAssistTracker,
			Trap::HazardAssistTracker::DURATION);
	}

	// Java: int damage = Math.round(finalTarget.HT/2f + finalTarget.HP/2f);
	// (:96)
	int32_t damage = spd::Math::round(
		static_cast<float>(targetRef->HT) / 2.0f +
		static_cast<float>(targetRef->HP) / 2.0f);

	// Java: if (finalTarget == Dungeon.hero)
	//           damage = (int)Math.min(damage, finalTarget.HT*0.9f); (:99-101)
	// Math.min(int, float) resolves to min(float, float) in Java; the cast to
	// int truncates. toInt is Java's saturating float->int cast.
	if (isDungeonHero(*targetRef)) {
		damage = spd::Math::toInt(spd::Math::min(
			static_cast<float>(damage),
			static_cast<float>(targetRef->HT) * 0.9f));
	}

	// Java: if (Dungeon.level.heroFOV[pos]
	//           || Dungeon.level.heroFOV[target.pos]) (:104)
	const bool inFov =
		heroFovAt(level, pos, "GrimTrap::activate") ||
		heroFovAt(level, targetRef->pos, "GrimTrap::activate");

	// Java's visible branch damages inside the MagicMissile callback and its
	// invisible branch damages directly; the missile is VFX, so both apply
	// the same finalDmg here, at once (the WornDartTrap convention).
	// Java: finalTarget.damage(finalDmg, GrimTrap.this); (:112/:130)
	targetRef->damage(damage, actors::Char::DamageSource(kName));

	if (inFov && isDungeonHero(*targetRef) && !targetRef->isAlive()) {
		// Java: if (!finalTarget.isAlive()) {
		//           Badges.validateDeathFromGrimOrDisintTrap();
		//           Dungeon.fail( GrimTrap.this );
		//           GLog.n( Messages.get(GrimTrap.class, "ondeath") );
		//           if (reclaimed) Badges.validateDeathFromFriendlyMagic();
		//       } (:113-120)
		Badges::validateDeathFromGrimOrDisintTrap();
		Dungeon::fail(spd::findClass(javaClassName()));
		utils::GLog::n(messages::Messages::get(messageClass(), "ondeath"));
		if (reclaimed) {
			Badges::validateDeathFromFriendlyMagic();
		}
	}
}

const char* GrimTrap::javaClassName() const {
	return kName;
}

bool GrimTrap::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Trap::isInstanceOf(javaClassName);
}

const messages::MessageClass* GrimTrap::messageClass() const {
	static const messages::MessageClass kChain{kName, Trap::messageClass()};
	return &kChain;
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.GrimTrap", GrimTrap);

}  // namespace

}  // namespace traps
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
