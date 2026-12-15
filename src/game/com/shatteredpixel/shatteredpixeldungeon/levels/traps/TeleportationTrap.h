// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.traps.
// TeleportationTrap (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/traps/
//   TeleportationTrap.java (77 lines)
//
// PORTED:
//   * the instance initializer (:41-44): color = TEAL, shape = DOTS;
//   * activate()'s NEIGHBOURS9 walk and its per-cell structure: the Char
//     lookup, the Heap lookup and the Heap.Type.HEAP gate (:49-60);
//   * a Heap that is NOT a plain HEAP (a shop, chest, tomb, ...) is left
//     alone, exactly like Java;
//   * name()/desc() through Trap's Messages lookup.
//
// GUARDED (unported dependencies; the Java lines are named in the .cpp):
//   * any Char on one of the nine cells (:50-58): ScrollOfTeleportation and
//     its teleportChar() are unported, and so is the HUNTING -> WANDERING
//     reset plus the HazardAssistTracker prolong that follow a successful
//     teleport.
//   * a plain HEAP (:59-73): Level::drop is still a loud stub in this tree.
//     Honeypot.ShatteredPot, Sample and CellEmitter/Speck are unported too.
//     Heap::pickUp() IS ported, but its result would have nowhere to go, so
//     the refusal happens BEFORE the heap is mutated -- a picked-up item is
//     never lost silently (the Thief::rollToDropLoot convention).
//
// A null Dungeon.level is Java's NPE at Dungeon.level.heaps and is raised as
// NullPointerException.
//
// The class registers itself by hand in TeleportationTrap.cpp, so the
// generated save registry drops its stub.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/Trap.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace traps {

class TeleportationTrap : public Trap {
public:
	// Java's instance initializer (:41-44).
	TeleportationTrap();

	// Java: @Override public void activate() (:46-76).
	void activate() override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

}  // namespace traps
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
