// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.traps.
// CorrosionTrap (SPN v4.0.3), implementation. CorrosionTrap.h owns the scope
// and the guard notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/CorrosionTrap.h"

#include <cstdint>
#include <cstring>
#include <memory>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/CorrosiveGas.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.CorrosionTrap";
const char* const kCorrosiveGas =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.CorrosiveGas";
const char* const kHazardAssistTracker =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.Trap$"
	"HazardAssistTracker";

// See the header's LINK ANCHOR note. The volatile read in activate() stops
// the optimiser from discarding it (a plain `(void)` is dropped at -O2).
spd::Ref<actors::blobs::CorrosiveGas> (*volatile const kLinkCorrosiveGas)() =
	[]() { return spd::makeRef<actors::blobs::CorrosiveGas>(); };

// Java dereferences Dungeon.level directly (Blob.seed's static overload):
// a null level is its NullPointerException.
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
			"CorrosionTrap::activate: %s has no shared owner, so "
			"Buff::prolong cannot take a Ref<Char>",
			ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

// Java's instance initializer (:36-39).
CorrosionTrap::CorrosionTrap() {
	color = GREY;
	shape = GRILL;
}

// Java: @Override public void activate() (:41-57)
void CorrosionTrap::activate() {
	(void)requireLevel("CorrosionTrap::activate");

	const spd::Class* const corrosiveGasClass = spd::findClass(kCorrosiveGas);
	if (corrosiveGasClass == nullptr) {
		spd::throwJavaException(
			"ClassNotFoundException",
			"CorrosionTrap::activate: no C++ class is registered under \"%s\"",
			kCorrosiveGas);
	}

	// Java: CorrosiveGas corrosiveGas =
	//           Blob.seed(pos, 80 + 5*scalingDepth(), CorrosiveGas.class);
	// (:44)
	const spd::Ref<actors::blobs::Blob> seeded = actors::blobs::Blob::seed(
		pos, 80 + 5 * scalingDepth(), corrosiveGasClass);
	if (!seeded) {
		// Java would NPE at corrosiveGas.setStrength below.
		spd::throwJavaException(
			"NullPointerException",
			"CorrosionTrap::activate: Blob.seed returned null");
	}

	// Java's generic return inserts a checkcast to CorrosiveGas: a registry
	// entry of the wrong type is a ClassCastException, not a blind downcast.
	if (!seeded->isInstanceOf(kCorrosiveGas)) {
		spd::throwJavaException(
			"ClassCastException",
			"CorrosionTrap::activate: \"%s\" is not a CorrosiveGas",
			seeded->javaClassName());
	}
	const spd::Ref<actors::blobs::CorrosiveGas> corrosiveGas =
		std::static_pointer_cast<actors::blobs::CorrosiveGas>(seeded);

	// Java: Sample.INSTANCE.play(Assets.Sounds.GAS); (:45) -- audio only.

	// Java: corrosiveGas.setStrength(1 + scalingDepth()/4); (:47) -- integer
	// division, exactly like Java.
	corrosiveGas->setStrength(1 + scalingDepth() / 4);

	// Linker anchor, not a call: see kLinkCorrosiveGas.
	(void)kLinkCorrosiveGas;

	// Java: for( int i : PathFinder.NEIGHBOURS9) { ... } (:49-53)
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

	// Java: GameScene.add(corrosiveGas) -> Actor.add plus a blob sprite.
	// The sprite is VFX and skipped; scheduling the blob is real state.
	actors::Actor::add(corrosiveGas);
}

const char* CorrosionTrap::javaClassName() const {
	return kName;
}

bool CorrosionTrap::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Trap::isInstanceOf(javaClassName);
}

const messages::MessageClass* CorrosionTrap::messageClass() const {
	static const messages::MessageClass kChain{kName, Trap::messageClass()};
	return &kChain;
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.CorrosionTrap",
	CorrosionTrap);

}  // namespace

}  // namespace traps
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
