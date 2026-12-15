// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.traps.
// ToxicTrap (SPN v4.0.3), implementation. ToxicTrap.h owns the scope and
// the guard notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/ToxicTrap.h"

#include <cstdint>
#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/ToxicGas.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.ToxicTrap";
const char* const kToxicGas =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.ToxicGas";
const char* const kHazardAssistTracker =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.Trap$"
	"HazardAssistTracker";

// See the header's LINK ANCHOR note. The volatile read in activate() stops
// the optimiser from discarding it (a plain `(void)` is dropped at -O2).
spd::Ref<actors::blobs::ToxicGas> (*volatile const kLinkToxicGas)() = []() {
	return spd::makeRef<actors::blobs::ToxicGas>();
};

// Java dereferences Dungeon.level directly (Blob.seed's static overload and
// the map lookups): a null level is its NullPointerException.
Level& requireLevel(const char* where) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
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
			"ToxicTrap::activate: %s has no shared owner, so Buff::prolong "
			"cannot take a Ref<Char>",
			ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

// Java's instance initializer (:34-38).
ToxicTrap::ToxicTrap() {
	color = GREEN;
	shape = GRILL;
}

// Java: @Override public void activate() (:40-53)
void ToxicTrap::activate() {
	(void)requireLevel("ToxicTrap::activate");

	// Java: GameScene.add( Blob.seed( pos, 300 + 20 * scalingDepth(),
	//                                 ToxicGas.class ) ); (:41)
	const spd::Class* const toxicGas = spd::findClass(kToxicGas);
	if (toxicGas == nullptr) {
		spd::throwJavaException(
			"ClassNotFoundException",
			"ToxicTrap::activate: no C++ class is registered under \"%s\"",
			kToxicGas);
	}
	const spd::Ref<actors::blobs::Blob> gas =
		actors::blobs::Blob::seed(pos, 300 + 20 * scalingDepth(), toxicGas);
	if (!gas) {
		// Java's GameScene.add(null) NPE'd at Actor.add(actor.id()).
		spd::throwJavaException(
			"NullPointerException",
			"ToxicTrap::activate: Blob.seed returned null");
	}
	// Java: GameScene.add(gas) -> Actor.add(gas) plus a blob sprite.
	// The sprite is VFX and skipped; scheduling the blob is real state.
	actors::Actor::add(gas);

	// See the header's LINK ANCHOR note: keep ToxicGas.cpp.obj (and its
	// registration) in the link.
	(void)kLinkToxicGas;

	// Java: Sample.INSTANCE.play(Assets.Sounds.GAS); (:42) -- audio only.

	// Java: for( int i : PathFinder.NEIGHBOURS9) { ... } (:45-49)
	for (const int32_t offset :
	     spd::game::com::watabou::utils::PathFinder::NEIGHBOURS9) {
		const int cell = pos + offset;

		// Java: Actor.findChar(pos+i) instanceof Mob, then the same
		// lookup again for the prolong. One lookup is equivalent in the
		// single-threaded port.
		actors::Char* const ch = actors::Actor::findChar(cell);
		if (ch != nullptr && isMob(*ch)) {
			actors::buffs::Buff::prolong<Trap::HazardAssistTracker>(
				refOf(*ch), kHazardAssistTracker,
				Trap::HazardAssistTracker::DURATION);
		}
	}
}

const char* ToxicTrap::javaClassName() const {
	return kName;
}

bool ToxicTrap::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Trap::isInstanceOf(javaClassName);
}

const messages::MessageClass* ToxicTrap::messageClass() const {
	static const messages::MessageClass kChain{kName, Trap::messageClass()};
	return &kChain;
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.ToxicTrap",
	ToxicTrap);

}  // namespace

}  // namespace traps
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
