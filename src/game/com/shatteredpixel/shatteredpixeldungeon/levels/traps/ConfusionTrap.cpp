// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.traps.
// ConfusionTrap (SPN v4.0.3), implementation. ConfusionTrap.h owns the scope
// and the guard notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/ConfusionTrap.h"

#include <cstdint>
#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/ConfusionGas.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.ConfusionTrap";
const char* const kConfusionGas =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.ConfusionGas";
const char* const kHazardAssistTracker =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.Trap$"
	"HazardAssistTracker";

// See the header's LINK ANCHOR note. The volatile read in activate() stops
// the optimiser from discarding it (a plain `(void)` is dropped at -O2).
spd::Ref<actors::blobs::ConfusionGas> (*volatile const kLinkConfusionGas)() =
	[]() { return spd::makeRef<actors::blobs::ConfusionGas>(); };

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
			"ConfusionTrap::activate: %s has no shared owner, so "
			"Buff::prolong cannot take a Ref<Char>",
			ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

// Java's instance initializer (:37-40).
ConfusionTrap::ConfusionTrap() {
	color = TEAL;
	shape = GRILL;
}

// Java: @Override public void activate() (:42-53)
void ConfusionTrap::activate() {
	(void)requireLevel("ConfusionTrap::activate");

	const spd::Class* const confusionGas = spd::findClass(kConfusionGas);
	if (confusionGas == nullptr) {
		spd::throwJavaException(
			"ClassNotFoundException",
			"ConfusionTrap::activate: no C++ class is registered under \"%s\"",
			kConfusionGas);
	}

	// Java: GameScene.add( Blob.seed( pos, 300 + 20 * scalingDepth(),
	//                                 ConfusionGas.class ) ); (:44)
	const spd::Ref<actors::blobs::Blob> gas =
		actors::blobs::Blob::seed(pos, 300 + 20 * scalingDepth(),
		                         confusionGas);
	if (!gas) {
		// Java's GameScene.add(null) NPE'd at Actor.add(actor.id()).
		spd::throwJavaException(
			"NullPointerException",
			"ConfusionTrap::activate: Blob.seed returned null");
	}
	// Java: GameScene.add(gas) -> Actor.add(gas) plus a blob sprite.
	// The sprite is VFX and skipped; scheduling the blob is real state.
	actors::Actor::add(gas);

	// See the header's LINK ANCHOR note: keep ConfusionGas.cpp.obj (and its
	// registration) in the link.
	(void)kLinkConfusionGas;

	// Java: Sample.INSTANCE.play(Assets.Sounds.GAS); (:45) -- audio only.

	// Java: for( int i : PathFinder.NEIGHBOURS9) { ... } (:47-51)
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

const char* ConfusionTrap::javaClassName() const {
	return kName;
}

bool ConfusionTrap::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Trap::isInstanceOf(javaClassName);
}

const messages::MessageClass* ConfusionTrap::messageClass() const {
	static const messages::MessageClass kChain{kName, Trap::messageClass()};
	return &kChain;
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.ConfusionTrap",
	ConfusionTrap);

}  // namespace

}  // namespace traps
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
