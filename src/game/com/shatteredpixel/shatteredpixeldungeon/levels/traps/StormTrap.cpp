// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.traps.
// StormTrap (SPN v4.0.3), implementation. StormTrap.h owns the scope and the
// guard notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/StormTrap.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Electricity.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/watabou/utils/BArray.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.StormTrap";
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
			"StormTrap::activate: %s has no shared owner, so "
			"Buff::prolong cannot take a Ref<Char>",
			ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

// Java's instance initializer (:38-41).
StormTrap::StormTrap() {
	color = YELLOW;
	shape = STARS;
}

// Java: @Override public void activate() (:43-59)
void StormTrap::activate() {
	Level& level = requireLevel("StormTrap::activate");

	// Java: if (Dungeon.level.heroFOV[pos]) { Sample...; } (:46-48) -- audio
	// only; the unchecked heroFOV read stays.
	(void)heroFovAt(level, pos, "StormTrap::activate");

	// Java: PathFinder.buildDistanceMap(
	//     pos, BArray.not( Dungeon.level.solid, null ), 2 ); (:50)
	using spd::game::com::watabou::utils::BArray;
	using spd::game::com::watabou::utils::BoolArray;
	using spd::game::com::watabou::utils::PathFinder;
	const BoolArray passable = BArray::not_(level.solid, nullptr);
	PathFinder::buildDistanceMap(pos, passable, 2);

	const spd::Class* const electricity = spd::findClass(kElectricity);
	if (electricity == nullptr) {
		spd::throwJavaException(
			"ClassNotFoundException",
			"StormTrap::activate: no C++ class is registered under \"%s\"",
			kElectricity);
	}

	// See the header's LINK ANCHOR note: keep Electricity.cpp.obj (and its
	// registration) in the link.
	(void)kLinkElectricity;

	// Java: for (int i = 0; i < PathFinder.distance.length; i++)
	//           if (PathFinder.distance[i] < Integer.MAX_VALUE) { ... }
	// (:51-58)
	for (size_t i = 0; i < PathFinder::distance.size(); ++i) {
		if (PathFinder::distance[i] >= spd::Integer::MAX_VALUE) {
			continue;
		}
		const int cell = static_cast<int>(i);

		// Java: GameScene.add(Blob.seed(i, 20, Electricity.class)); (:53)
		const spd::Ref<actors::blobs::Blob> gas =
			actors::blobs::Blob::seed(cell, 20, electricity);
		if (!gas) {
			// Java's GameScene.add(null) NPE'd at Actor.add(actor.id()).
			spd::throwJavaException(
				"NullPointerException",
				"StormTrap::activate: Blob.seed returned null");
		}
		// Java: GameScene.add(gas) -> Actor.add(gas) plus a blob sprite. The
		// sprite is VFX and skipped; scheduling the blob is real state.
		actors::Actor::add(gas);

		// Java: if (Actor.findChar(i) instanceof Mob)
		//           Buff.prolong(..., Trap.HazardAssistTracker.class,
		//                        HazardAssistTracker.DURATION); (:54-56)
		actors::Char* const ch = actors::Actor::findChar(cell);
		if (ch != nullptr && isMob(*ch)) {
			actors::buffs::Buff::prolong<Trap::HazardAssistTracker>(
				refOf(*ch), kHazardAssistTracker,
				Trap::HazardAssistTracker::DURATION);
		}
	}
}

const char* StormTrap::javaClassName() const {
	return kName;
}

bool StormTrap::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Trap::isInstanceOf(javaClassName);
}

const messages::MessageClass* StormTrap::messageClass() const {
	static const messages::MessageClass kChain{kName, Trap::messageClass()};
	return &kChain;
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.StormTrap",
	StormTrap);

}  // namespace

}  // namespace traps
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
