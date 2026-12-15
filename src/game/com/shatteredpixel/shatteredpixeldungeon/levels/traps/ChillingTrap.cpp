// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.traps.
// ChillingTrap (SPN v4.0.3), implementation. ChillingTrap.h owns the scope and
// the guard notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/ChillingTrap.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Freezing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/watabou/utils/PathFinder.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace traps {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.ChillingTrap";
const char* const kFreezing =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Freezing";
const char* const kHazardAssistTracker =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.Trap$"
	"HazardAssistTracker";

// See the header's LINK ANCHOR note. The volatile read in activate() stops
// the optimiser from discarding it (a plain `(void)` is dropped at -O2).
spd::Ref<actors::blobs::Freezing> (*volatile const kLinkFreezing)() = []() {
	return spd::makeRef<actors::blobs::Freezing>();
};

// Java dereferences Dungeon.level directly (heroFOV, solid and Blob.seed's
// static overload): a null level is its NullPointerException.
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
			"ChillingTrap::activate: %s has no shared owner, so "
			"Buff::prolong cannot take a Ref<Char>",
			ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

// Java's instance initializer (:38-41).
ChillingTrap::ChillingTrap() {
	color = WHITE;
	shape = DOTS;
}

// Java: @Override public void activate() (:43-58)
void ChillingTrap::activate() {
	Level& level = requireLevel("ChillingTrap::activate");

	// Java: if (Dungeon.level.heroFOV[pos]) { Splash.at(...); play(...); }
	// (:45-48) -- the splash is VFX and the sound is audio only; the unchecked
	// heroFOV read stays.
	(void)heroFovAt(level, pos, "ChillingTrap::activate");

	const spd::Class* const freezing = spd::findClass(kFreezing);
	if (freezing == nullptr) {
		spd::throwJavaException(
			"ClassNotFoundException",
			"ChillingTrap::activate: no C++ class is registered under \"%s\"",
			kFreezing);
	}

	// See the header's LINK ANCHOR note: keep Freezing.cpp.obj (and its
	// registration) in the link.
	(void)kLinkFreezing;

	// Java: for( int i : PathFinder.NEIGHBOURS9) { ... } (:50-57)
	for (const int32_t offset :
	     spd::game::com::watabou::utils::PathFinder::NEIGHBOURS9) {
		const int cell = pos + offset;

		// Java: Dungeon.level.solid[pos + i] -- an out-of-range cell is
		// Java's ArrayIndexOutOfBoundsException on the boolean[].
		if (cell < 0 || static_cast<size_t>(cell) >= level.solid.size()) {
			spd::throwJavaException(
				"ArrayIndexOutOfBoundsException",
				"ChillingTrap::activate: cell %d, solid length %d", cell,
				static_cast<int>(level.solid.size()));
		}
		if (level.solid[static_cast<size_t>(cell)] != 0) {
			continue;
		}

		// Java: GameScene.add( Blob.seed( pos+i, 10, Freezing.class ) );
		// (:52)
		const spd::Ref<actors::blobs::Blob> gas =
			actors::blobs::Blob::seed(cell, 10, freezing);
		if (!gas) {
			// Java's GameScene.add(null) NPE'd at Actor.add(actor.id()).
			spd::throwJavaException(
				"NullPointerException",
				"ChillingTrap::activate: Blob.seed returned null");
		}
		// Java: GameScene.add(gas) -> Actor.add(gas) plus a blob sprite.
		// The sprite is VFX and skipped; scheduling the blob is real state.
		actors::Actor::add(gas);

		// Java: if (Actor.findChar(pos+i) instanceof Mob)
		//           Buff.prolong(..., Trap.HazardAssistTracker.class,
		//                        HazardAssistTracker.DURATION); (:53-56)
		actors::Char* const ch = actors::Actor::findChar(cell);
		if (ch != nullptr && isMob(*ch)) {
			actors::buffs::Buff::prolong<Trap::HazardAssistTracker>(
				refOf(*ch), kHazardAssistTracker,
				Trap::HazardAssistTracker::DURATION);
		}
	}
}

const char* ChillingTrap::javaClassName() const {
	return kName;
}

bool ChillingTrap::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Trap::isInstanceOf(javaClassName);
}

const messages::MessageClass* ChillingTrap::messageClass() const {
	static const messages::MessageClass kChain{kName, Trap::messageClass()};
	return &kChain;
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.ChillingTrap",
	ChillingTrap);

}  // namespace

}  // namespace traps
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
