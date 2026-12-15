// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.traps.
// BlazingTrap (SPN v4.0.3), implementation. BlazingTrap.h owns the scope and
// the guard notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/BlazingTrap.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Fire.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.BlazingTrap";
const char* const kFire =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Fire";
const char* const kHazardAssistTracker =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.Trap$"
	"HazardAssistTracker";

// See the header's LINK ANCHOR note. The volatile read in activate() stops
// the optimiser from discarding it (a plain `(void)` is dropped at -O2).
spd::Ref<actors::blobs::Fire> (*volatile const kLinkFire)() = []() {
	return spd::makeRef<actors::blobs::Fire>();
};

// Java dereferences Dungeon.level directly (solid, pit, water):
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
			"BlazingTrap::activate: %s has no shared owner, so "
			"Buff::prolong cannot take a Ref<Char>",
			ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

// Java's instance initializer (:40-43).
BlazingTrap::BlazingTrap() {
	color = ORANGE;
	shape = STARS;
}

// Java: @Override public void activate() (:46-63)
void BlazingTrap::activate() {
	Level& level = requireLevel("BlazingTrap::activate");

	const spd::Class* const fire = spd::findClass(kFire);
	if (fire == nullptr) {
		spd::throwJavaException(
			"ClassNotFoundException",
			"BlazingTrap::activate: no C++ class is registered under \"%s\"",
			kFire);
	}

	// See the header's LINK ANCHOR note: keep Fire.cpp.obj (and its
	// registration) in the link.
	(void)kLinkFire;

	// Java: PathFinder.buildDistanceMap( pos,
	//             BArray.not( Dungeon.level.solid, null ), 2 ); (:48)
	const spd::game::com::watabou::utils::BoolArray passable =
		spd::game::com::watabou::utils::BArray::not_(level.solid, nullptr);
	spd::game::com::watabou::utils::PathFinder::buildDistanceMap(pos, passable,
	                                                             2);

	// Java: for (int i = 0; i < PathFinder.distance.length; i++) (:49)
	const std::vector<int32_t>& distance =
		spd::game::com::watabou::utils::PathFinder::distance;
	for (int i = 0; i < static_cast<int>(distance.size()); ++i) {
		// Java: if (PathFinder.distance[i] < Integer.MAX_VALUE) (:50)
		if (distance[static_cast<size_t>(i)] >= spd::Integer::MAX_VALUE) {
			continue;
		}

		// Java: if (Dungeon.level.pit[i] || Dungeon.level.water[i])
		//           GameScene.add(Blob.seed(i, 1, Fire.class));
		//       else
		//           GameScene.add(Blob.seed(i, 5, Fire.class)); (:51-55)
		const int32_t amount =
			(level.pit[static_cast<size_t>(i)] != 0 ||
			 level.water[static_cast<size_t>(i)] != 0)
				? 1
				: 5;
		const spd::Ref<actors::blobs::Blob> blaze =
			actors::blobs::Blob::seed(i, amount, fire);
		if (!blaze) {
			// Java's GameScene.add(null) NPE'd at Actor.add(actor.id()).
			spd::throwJavaException(
				"NullPointerException",
				"BlazingTrap::activate: Blob.seed returned null");
		}
		// Java: GameScene.add(...) -> Actor.add(blob) plus a blob sprite.
		// The sprite is VFX and skipped; scheduling the blob is real state.
		actors::Actor::add(blaze);

		// Java: CellEmitter.get(i).burst(FlameParticle.FACTORY, 5);
		// (:56) -- pure VFX, the effects package is unported.

		// Java: if (Actor.findChar(i) instanceof Mob)
		//           Buff.prolong(Actor.findChar(i),
		//                        Trap.HazardAssistTracker.class,
		//                        HazardAssistTracker.DURATION); (:57-59)
		actors::Char* const ch = actors::Actor::findChar(i);
		if (ch != nullptr && isMob(*ch)) {
			actors::buffs::Buff::prolong<Trap::HazardAssistTracker>(
				refOf(*ch), kHazardAssistTracker,
				Trap::HazardAssistTracker::DURATION);
		}
	}

	// Java: Sample.INSTANCE.play(Assets.Sounds.BURNING); (:62) -- audio only.
}

const char* BlazingTrap::javaClassName() const {
	return kName;
}

bool BlazingTrap::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Trap::isInstanceOf(javaClassName);
}

const messages::MessageClass* BlazingTrap::messageClass() const {
	static const messages::MessageClass kChain{kName, Trap::messageClass()};
	return &kChain;
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.BlazingTrap",
	BlazingTrap);

}  // namespace

}  // namespace traps
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
