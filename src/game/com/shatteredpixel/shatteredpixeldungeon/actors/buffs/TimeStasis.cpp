// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// TimeStasis (SPN v4.0.3), implementation. TimeStasis.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/TimeStasis.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Hunger.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.TimeStasis";

const char* const kHunger =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Hunger";

// Java's `this` for a Char is a GC reference; the port passes the shared
// reference (Burning.cpp's requireCharRef, same shape).
spd::Ref<Char> requireCharRef(Char& ch, const char* where) {
	spd::Ref<Char> ref = ch.weak_from_this().lock();
	if (!ref) {
		spd::throwJavaException(
			"IllegalStateException",
			"%s: unmanaged Char (%s); Buff::affect needs the shared "
			"reference Java's GC always had",
			where, ch.javaClassName());
	}
	return ref;
}

}  // namespace

// Java's instance initializer (:31-34).
TimeStasis::TimeStasis() {
	type = Buff::buffType::POSITIVE;
	// Java: actPriority = BUFF_PRIO-3 -- acts after all other buffs, so they
	// are prevented.
	actPriority_ = Actor::BUFF_PRIO - 3;
}

// Java (:37-54).
bool TimeStasis::attachTo(Char& target) {
	if (FlavourBuff::attachTo(target)) {
		target.invisible++;
		target.paralysed++;
		target.next();

		if (Dungeon::hero != nullptr) {
			Dungeon::observe();
		}

		return true;
	}
	return false;
}

// Java: @Override protected void spend(float time) (:56-65).
// C++ SHADOW, not an override (see TimeStasis.h): the frozen Actor.h declares
// spend() non-virtual, so only TimeStasis-typed calls reach this body -- which
// is exactly the Java call site that matters, Buff::affect<T>(target, name,
// duration) calling spend on the concrete T. Actor::spend is Java's super.
void TimeStasis::spend(float time) {
	Actor::spend(time);

	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"TimeStasis::spend: target is null (Java NPE'd at target.buff, "
			"TimeStasis.java:60)");
	}
	// Java: Hunger hunger = Buff.affect(target, Hunger.class);
	const spd::Ref<Hunger> hunger = Buff::affect<Hunger>(
		requireCharRef(*target, "TimeStasis::spend"), kHunger);
	// affect() never returns null in the port (it attaches or refuses
	// loudly), but Java's null check stays for shape.
	if (hunger != nullptr && !hunger->isStarving()) {
		// Java: hunger.affectHunger(cooldown(), true); -- overrideLimits, so
		// going into stasis never punishes the player.
		hunger->affectHunger(cooldown(), true);
	}
}

// Java (:67-73).
void TimeStasis::detach() {
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"TimeStasis::detach: target is null (Java NPE'd at "
			"target.invisible, TimeStasis.java:68)");
	}
	if (target->invisible > 0) {
		target->invisible--;
	}
	if (target->paralysed > 0) {
		target->paralysed--;
	}
	FlavourBuff::detach();
	// Java: Dungeon.observe(); -- no null guard there, so a null hero is the
	// NPE observe() would throw at hero.viewDistance (Dungeon.java:898).
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"TimeStasis::detach: Dungeon.hero is null (Java NPE'd in "
			"Dungeon.observe, Dungeon.java:898)");
	}
	Dungeon::observe();
}

// Java (:75-81): the CharSprite paralysed/invisible state. CharSprite is
// unported: with a null sprite nothing can happen, a real sprite refuses
// unless Java's body would do nothing at all.
void TimeStasis::fx(bool on) {
	if (target == nullptr || target->sprite == nullptr) {
		return;
	}
	if (on) {
		target->sprite->add(sprites::CharSprite::State::PARALYSED);
	} else {
		if (target->paralysed == 0) {
			target->sprite->remove(sprites::CharSprite::State::PARALYSED);
		}
		if (target->invisible == 0) {
			target->sprite->remove(sprites::CharSprite::State::INVISIBLE);
		}
	}
}

const char* TimeStasis::javaClassName() const {
	return kName;
}

bool TimeStasis::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* TimeStasis::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                            FlavourBuff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.TimeStasis",
	TimeStasis);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
