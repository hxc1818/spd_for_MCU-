// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.traps.
// WeakeningTrap (SPN v4.0.3), implementation. WeakeningTrap.h owns the scope
// and the guard notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/WeakeningTrap.h"

#include <cstddef>
#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Weakness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace traps {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.WeakeningTrap";
const char* const kWeakness =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Weakness";
const char* const kHazardAssistTracker =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.Trap$"
	"HazardAssistTracker";

// See the header's LINK ANCHOR note. The volatile read in activate() stops
// the optimiser from discarding it (a plain `(void)` is dropped at -O2).
spd::Ref<actors::buffs::Weakness> (*volatile const kLinkWeakness)() = []() {
	return spd::makeRef<actors::buffs::Weakness>();
};

// Java dereferences Dungeon.level directly (heroFOV): a null level is its
// NullPointerException.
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

// Java: `ch instanceof Mob`. Hero and Mob are the only direct Char
// subclasses in the Java tree and Hero has none, so on a non-null Char this
// is exactly "not a Hero" -- Char::asHero() is the port's hierarchy seam.
bool isMob(actors::Char& ch) {
	return ch.asHero() == nullptr;
}

// Buff::prolong takes a Ref<Char> because Char is Ref-owned. A Char without
// a shared owner cannot yield one (shared_from_this would hit bad_weak_ptr
// and terminate), so refuse first -- the Guard.cpp convention.
spd::Ref<actors::Char> refOf(actors::Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"WeakeningTrap::activate: %s has no shared owner, so "
			"Buff::prolong cannot take a Ref<Char>",
			ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

// Java's instance initializer (:35-38).
WeakeningTrap::WeakeningTrap() {
	color = GREEN;
	shape = WAVES;
}

// Java: @Override public void activate() (:40-57)
void WeakeningTrap::activate() {
	Level& level = requireLevel("WeakeningTrap::activate");

	// Java: if (Dungeon.level.heroFOV[ pos ]){
	//           CellEmitter.get(pos).burst(ShadowParticle.UP, 5); } (:42-44)
	// The burst is VFX only; the unchecked array read stays.
	(void)heroFovAt(level, pos, "WeakeningTrap::activate");

	// Java: Char ch = Actor.findChar( pos ); (:46)
	actors::Char* const ch = actors::Actor::findChar(pos);
	if (ch == nullptr) {
		return;
	}

	const spd::Ref<actors::Char> target = refOf(*ch);

	// Java: if (ch.properties().contains(Char.Property.BOSS)
	//           || ch.properties().contains(Char.Property.MINIBOSS))
	//           Buff.prolong( ch, Weakness.class, Weakness.DURATION/2f );
	// (:48-51)
	if (ch->properties().contains(actors::Char::Property::BOSS) ||
	    ch->properties().contains(actors::Char::Property::MINIBOSS)) {
		actors::buffs::Buff::prolong<actors::buffs::Weakness>(
			target, kWeakness, actors::buffs::Weakness::DURATION / 2.0f);
	}

	// Java: Buff.prolong( ch, Weakness.class, Weakness.DURATION*3f );
	// (:52)
	actors::buffs::Buff::prolong<actors::buffs::Weakness>(
		target, kWeakness, actors::buffs::Weakness::DURATION * 3.0f);

	// Linker anchor, not a call: see kLinkWeakness.
	(void)kLinkWeakness;

	// Java: if (ch instanceof Mob)
	//           Buff.prolong(ch, Trap.HazardAssistTracker.class,
	//                        HazardAssistTracker.DURATION); (:53-55)
	if (isMob(*ch)) {
		actors::buffs::Buff::prolong<Trap::HazardAssistTracker>(
			target, kHazardAssistTracker,
			Trap::HazardAssistTracker::DURATION);
	}
}

const char* WeakeningTrap::javaClassName() const {
	return kName;
}

bool WeakeningTrap::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Trap::isInstanceOf(javaClassName);
}

const messages::MessageClass* WeakeningTrap::messageClass() const {
	static const messages::MessageClass kChain{kName, Trap::messageClass()};
	return &kChain;
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.WeakeningTrap",
	WeakeningTrap);

}  // namespace

}  // namespace traps
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
