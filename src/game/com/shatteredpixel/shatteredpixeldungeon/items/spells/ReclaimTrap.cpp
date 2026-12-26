// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.spells.
// ReclaimTrap (SPN v4.0.3), implementation. ReclaimTrap.h owns the port's
// scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/spells/ReclaimTrap.h"

#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfRecharging.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/Trap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace spells {

using items::unportedMethod;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.spells.ReclaimTrap";
const char* const kReclaimedTrapName =
	"com.shatteredpixel.shatteredpixeldungeon.items.spells."
	"ReclaimTrap$ReclaimedTrap";
const char* const kTrapKey = "trap";

// Java's `this` for a Char is a GC reference; the port passes the shared
// reference (Drowsy.cpp's requireCharRef, same shape).
spd::Ref<actors::Char> requireCharRef(actors::Char& ch, const char* where) {
	spd::Ref<actors::Char> ref = ch.weak_from_this().lock();
	if (!ref) {
		spd::throwJavaException(
			"IllegalStateException",
			"%s: unmanaged Char (%s); Buff::affect needs the shared reference "
			"Java's GC always had",
			where, ch.javaClassName());
	}
	return ref;
}

// Java: Reflection.newInstance(trapClass).
spd::Ref<levels::traps::Trap> instantiateTrap(const spd::Class* const cls,
                                             const char* where) {
	if (cls == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"%s: no stored trap class (Java NPE'd on newInstance(null))",
			where);
	}
	spd::Bundlable* const raw = spd::newInstance(cls->name);
	if (raw == nullptr) {
		spd::throwJavaException(
			"ClassNotFoundException",
			"%s: no C++ class is registered under the Java name \"%s\"",
			where, cls->name);
	}
	return spd::Ref<levels::traps::Trap>(
		static_cast<levels::traps::Trap*>(raw));
}

}  // namespace

// Java's instance initializer (:45-51).
ReclaimTrap::ReclaimTrap() {
	image_ = sprites::ItemSpriteSheet::RECLAIM_TRAP;
	// Recipe.OUT_QUANTITY -- the nested Recipe is unported; its constant is 5.
	talentChance = 1.0f / 5.0f;
}

// Java (:54-92).
void ReclaimTrap::affectTarget(mechanics::Ballistica& bolt,
                               actors::hero::Hero& hero) {
	if (!bolt.collisionPos.has_value()) {
		spd::throwJavaException("NullPointerException",
		                        "ReclaimTrap::affectTarget: collisionPos is "
		                        "null (Java would unbox null)");
	}
	const spd::Ref<ReclaimedTrap> storedBuff =
		std::static_pointer_cast<ReclaimedTrap>(hero.buff(kReclaimedTrapName));
	const spd::Class* storedTrap = nullptr;

	if (storedBuff != nullptr) {
		storedTrap = storedBuff->trap;
		storedBuff->detach();
	}

	if (storedTrap == nullptr) {
		if (Dungeon::level == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"ReclaimTrap::affectTarget: Dungeon.level is null (Java NPE'd "
				"at Dungeon.level.traps, ReclaimTrap.java:62)");
		}
		const spd::Ref<levels::traps::Trap>* const found =
			Dungeon::level->traps.find(*bolt.collisionPos);
		if (found != nullptr && (*found)->active && (*found)->visible) {
			const spd::Ref<levels::traps::Trap> t = *found;
			// Even disarms traps that normally would not be.
			t->disarm();

			// Sample LIGHTNING -- audio.
			scrolls::ScrollOfRecharging::charge(hero);
			actors::buffs::Buff::affect<ReclaimedTrap>(
				requireCharRef(hero, "ReclaimTrap::affectTarget"),
				kReclaimedTrapName)
				->trap = spd::findClass(t->javaClassName());
			// Bestiary.setSeen(t.getClass()) -- Bestiary is unported.

		} else {
			utils::GLog::w(messages::Messages::get(messageClass(), "no_trap"));
		}

		// The spell is not consumed, so it does not count as a full use.
		actors::buffs::Invisibility::dispel();
		if (curUser == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"ReclaimTrap::affectTarget: curUser is null (Java NPE'd at "
				"curUser.spendAndNext, ReclaimTrap.java:84)");
		}
		curUser->spendAndNext(timeToCast());

	} else {
		const spd::Ref<levels::traps::Trap> t =
			instantiateTrap(storedTrap, "ReclaimTrap::affectTarget");

		t->pos = *bolt.collisionPos;
		t->reclaimed = true;
		// Bestiary.countEncounter(t.getClass()) -- Bestiary is unported.
		t->activate();

		onSpellused();
	}
}

// Java (:95-101).
spd::String ReclaimTrap::desc() {
	spd::String desc = Item::desc();
	if (Dungeon::hero != nullptr &&
	    Dungeon::hero->belongings.contains(this) &&
	    Dungeon::hero->buff(kReclaimedTrapName) != nullptr) {
		const spd::Ref<ReclaimedTrap> stored =
			std::static_pointer_cast<ReclaimedTrap>(
				Dungeon::hero->buff(kReclaimedTrapName));
		// Java: Messages.get(stored.trap, "name") -- the port needs an
		// instance for that Class's MessageClass chain.
		const spd::Ref<levels::traps::Trap> t = instantiateTrap(
			stored->trap, "ReclaimTrap::desc");
		desc = desc + "\n\n" +
		       messages::Messages::get(
			       messageClass(), "desc_trap",
			       messages::Messages::get(t->messageClass(), "name"));
	}
	return desc;
}

// Java (:122-126).
int ReclaimTrap::value() {
	return static_cast<int>(60 * (quantity() / 5.0f));
}

// Java (:128-130).
int ReclaimTrap::energyVal() {
	return static_cast<int>(12 * (quantity() / 5.0f));
}

// ---------------------------------------------------------------------------
// ReclaimTrap$ReclaimedTrap (Java :132-157).
// ---------------------------------------------------------------------------

// Java's instance initializer (:134-136).
ReclaimTrap::ReclaimedTrap::ReclaimedTrap() {
	revivePersists = true;
}

// Java (:140-144).
void ReclaimTrap::ReclaimedTrap::storeInBundle(spd::Bundle& bundle) const {
	actors::buffs::Buff::storeInBundle(bundle);
	bundle.putClass(kTrapKey, trap);
}

// Java (:146-148).
void ReclaimTrap::ReclaimedTrap::restoreFromBundle(spd::Bundle& bundle) {
	actors::buffs::Buff::restoreFromBundle(bundle);
	trap = bundle.getClass(kTrapKey);
}

const char* ReclaimTrap::ReclaimedTrap::javaClassName() const {
	return kReclaimedTrapName;
}

bool ReclaimTrap::ReclaimedTrap::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kReclaimedTrapName) == 0 ||
	       actors::buffs::Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* ReclaimTrap::ReclaimedTrap::messageClass() const {
	static const messages::MessageClass kChain{
		kReclaimedTrapName, actors::buffs::Buff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* ReclaimTrap::javaClassName() const {
	return kName;
}

const messages::MessageClass* ReclaimTrap::staticMessageClass() {
	static const messages::MessageClass kReclaimTrapClass{
		kName, TargetedSpell::staticMessageClass()};
	return &kReclaimTrapClass;
}

const messages::MessageClass* ReclaimTrap::messageClass() const {
	return staticMessageClass();
}

bool ReclaimTrap::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       TargetedSpell::isInstanceOf(javaClassName);
}

namespace {

const bool kRegisteredReclaimTrap = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.spells.ReclaimTrap",
	ReclaimTrap);
const bool kRegisteredReclaimedTrap = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.spells."
	"ReclaimTrap$ReclaimedTrap",
	ReclaimTrap::ReclaimedTrap);

}  // namespace

}  // namespace spells
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
