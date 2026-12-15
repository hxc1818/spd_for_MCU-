// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.traps.
// TeleportationTrap (SPN v4.0.3), implementation. TeleportationTrap.h owns the
// scope and the guard notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/TeleportationTrap.h"

#include <cstdint>
#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfTeleportation.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.TeleportationTrap";
const char* const kHazardAssistTracker =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.Trap$"
	"HazardAssistTracker";

// Loud refusal for a dependency that has no port yet (the Trap.cpp policy):
// a silent skip would act on missing state.
[[noreturn]] void unportedMethod(const char* method, const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not implemented yet: it needs %s, which is not ported", method,
		dependency);
}

// Java: `ch instanceof Mob` (Hero has no subclasses in the Java tree).
bool isMob(actors::Char& ch) {
	return ch.asHero() == nullptr;
}

// Buff::prolong takes a Ref<Char>; refuse a Char without a shared owner first
// (the GeyserTrap convention).
spd::Ref<actors::Char> refOf(actors::Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"TeleportationTrap::activate: %s has no shared owner, so "
			"Buff::prolong cannot take a Ref<Char>",
			ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

// Java's instance initializer (:41-44).
TeleportationTrap::TeleportationTrap() {
	color = TEAL;
	shape = DOTS;
}

// Java: @Override public void activate() (:46-76)
void TeleportationTrap::activate() {
	// Java: for (int i : PathFinder.NEIGHBOURS9) (:49)
	for (const int32_t offset :
	     spd::game::com::watabou::utils::PathFinder::NEIGHBOURS9) {
		const int cell = pos + offset;

		// Java: Char ch = Actor.findChar(pos + i); (:50)
		actors::Char* const ch = actors::Actor::findChar(cell);
		if (ch != nullptr) {
			// Java: if (ScrollOfTeleportation.teleportChar(ch)) {
			//           if (ch instanceof Mob &&
			//               ((Mob) ch).state == ((Mob) ch).HUNTING) {
			//               ((Mob) ch).state = ((Mob) ch).WANDERING;
			//               Buff.prolong(ch, HazardAssistTracker...); } }
			// (:52-57)
			if (items::scrolls::ScrollOfTeleportation::teleportChar(*ch)) {
				if (isMob(*ch)) {
					actors::mobs::Mob& mob =
						static_cast<actors::mobs::Mob&>(*ch);
					if (mob.state == mob.HUNTING) {
						mob.state = mob.WANDERING;
						actors::buffs::Buff::prolong<
							Trap::HazardAssistTracker>(
							refOf(*ch), kHazardAssistTracker,
							Trap::HazardAssistTracker::DURATION);
					}
				}
			}
		}

		// Java: Heap heap = Dungeon.level.heaps.get(pos + i); (:59)
		Level* const level = Dungeon::level.get();
		if (level == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"TeleportationTrap::activate: Dungeon.level is null "
				"(TeleportationTrap.java:59)");
		}
		const spd::Ref<items::Heap> heap = level->heaps.get(cell);

		// Java: if (heap != null && heap.type == Heap.Type.HEAP) (:60)
		if (heap != nullptr && heap->type == items::Heap::Type::HEAP) {
			// Java: int cell = Dungeon.level.randomRespawnCell(null);
			//       Item item = heap.pickUp();
			//       if (cell != -1) {
			//           Dungeon.level.drop(item, cell);
			//           if (item instanceof Honeypot.ShatteredPot) ...
			//           Sample...; CellEmitter...; } (:61-73)
			// randomRespawnCell(), Heap::pickUp and Honeypot.ShatteredPot
			// are ported, but the picked-up item has nowhere to go:
			// Level::drop is a loud stub, and Sample and CellEmitter/Speck
			// are unported. Refuse BEFORE mutating the heap, so no item is
			// lost silently (the Thief::rollToDropLoot convention).
			unportedMethod(
				"TeleportationTrap::activate(heap)",
				"Level::drop, Sample and CellEmitter/Speck (Heap::pickUp and "
				"Honeypot.ShatteredPot are ported but the picked-up item has "
				"nowhere to go)");
		}
	}
}

const char* TeleportationTrap::javaClassName() const {
	return kName;
}

bool TeleportationTrap::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Trap::isInstanceOf(javaClassName);
}

const messages::MessageClass* TeleportationTrap::messageClass() const {
	static const messages::MessageClass kChain{kName, Trap::messageClass()};
	return &kChain;
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.TeleportationTrap",
	TeleportationTrap);

}  // namespace

}  // namespace traps
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
