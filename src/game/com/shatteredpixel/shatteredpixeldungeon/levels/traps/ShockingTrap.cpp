// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.traps.
// ShockingTrap (SPN v4.0.3), implementation. ShockingTrap.h owns the scope and
// the guard notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/ShockingTrap.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Electricity.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.ShockingTrap";
const char* const kElectricity =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Electricity";
const char* const kHazardAssistTracker =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.Trap$"
	"HazardAssistTracker";

// See the header's LINK ANCHOR note. The volatile read in activate() stops the
// optimiser from discarding it (a plain `(void)` is dropped at -O2).
spd::Ref<actors::blobs::Electricity> (*volatile const kLinkElectricity)() =
	[]() { return spd::makeRef<actors::blobs::Electricity>(); };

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

// Java indexes Dungeon.level.solid[pos+i] unchecked; the border walk can run
// off the array only when pos itself is near an edge, same rule as heroFOV.
bool solidAt(Level& level, int cell, const char* where) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.solid.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"%s: solid[%d], length %d", where, cell,
			static_cast<int>(level.solid.size()));
	}
	return level.solid[static_cast<size_t>(cell)] != 0;
}

// Java: `ch instanceof Mob`. Hero and Mob are the only direct Char
// subclasses in the Java tree and Hero has none, so on a non-null Char this
// is exactly "not a Hero" -- Char::asHero() is the port's hierarchy seam.
bool isMob(actors::Char& ch) {
	return ch.asHero() == nullptr;
}

// Buff::prolong takes a Ref<Char> because Char is Ref-owned. A Char without a
// shared owner cannot yield one (shared_from_this would hit bad_weak_ptr and
// terminate), so refuse first -- the Guard.cpp convention.
spd::Ref<actors::Char> refOf(actors::Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"ShockingTrap::activate: %s has no shared owner, so "
			"Buff::prolong cannot take a Ref<Char>",
			ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

// Java's instance initializer (:37-40).
ShockingTrap::ShockingTrap() {
	color = YELLOW;
	shape = DOTS;
}

// Java: @Override public void activate() (:42-57)
void ShockingTrap::activate() {
	Level& level = requireLevel("ShockingTrap::activate");

	// Java: if (Dungeon.level.heroFOV[pos]) { Sample...; } (:45-47) -- audio
	// only; the unchecked heroFOV read stays.
	(void)heroFovAt(level, pos, "ShockingTrap::activate");

	const spd::Class* const electricity = spd::findClass(kElectricity);
	if (electricity == nullptr) {
		spd::throwJavaException(
			"ClassNotFoundException",
			"ShockingTrap::activate: no C++ class is registered under \"%s\"",
			kElectricity);
	}

	// See the header's LINK ANCHOR note: keep Electricity.cpp.obj (and its
	// registration) in the link.
	(void)kLinkElectricity;

	// Java: for( int i : PathFinder.NEIGHBOURS9) { ... } (:49-56)
	for (const int32_t offset :
	     spd::game::com::watabou::utils::PathFinder::NEIGHBOURS9) {
		const int cell = pos + offset;

		// Java: if (!Dungeon.level.solid[pos + i])
		//           GameScene.add(Blob.seed(pos + i, 10, Electricity.class));
		// (:50-52)
		if (!solidAt(level, cell, "ShockingTrap::activate")) {
			const spd::Ref<actors::blobs::Blob> gas =
				actors::blobs::Blob::seed(cell, 10, electricity);
			if (!gas) {
				// Java's GameScene.add(null) NPE'd at Actor.add(actor.id()).
				spd::throwJavaException(
					"NullPointerException",
					"ShockingTrap::activate: Blob.seed returned null");
			}
			// Java: GameScene.add(gas) -> Actor.add(gas) plus a blob sprite.
			// The sprite is VFX and skipped; scheduling the blob is real
			// state.
			actors::Actor::add(gas);
		}

		// Java: if (Actor.findChar(pos+i) instanceof Mob)
		//           Buff.prolong(..., Trap.HazardAssistTracker.class,
		//                        HazardAssistTracker.DURATION); (:53-55)
		// Java calls findChar twice; it has no side effects, so one lookup
		// is the same object.
		actors::Char* const ch = actors::Actor::findChar(cell);
		if (ch != nullptr && isMob(*ch)) {
			actors::buffs::Buff::prolong<Trap::HazardAssistTracker>(
				refOf(*ch), kHazardAssistTracker,
				Trap::HazardAssistTracker::DURATION);
		}
	}
}

const char* ShockingTrap::javaClassName() const {
	return kName;
}

bool ShockingTrap::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Trap::isInstanceOf(javaClassName);
}

const messages::MessageClass* ShockingTrap::messageClass() const {
	static const messages::MessageClass kChain{kName, Trap::messageClass()};
	return &kChain;
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.ShockingTrap",
	ShockingTrap);

}  // namespace

}  // namespace traps
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
