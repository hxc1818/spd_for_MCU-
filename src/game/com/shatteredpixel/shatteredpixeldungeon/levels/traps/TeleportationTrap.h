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
//   * the char half (:50-58): ScrollOfTeleportation.teleportChar(ch), and on
//     success the Mob HUNTING -> WANDERING reset with the
//     Trap.HazardAssistTracker prolong (:52-57);
//   * a Heap that is NOT a plain HEAP (a shop, chest, tomb, ...) is left
//     alone, exactly like Java;
//   * name()/desc() through Trap's Messages lookup.
//
// PORTED: a plain HEAP (:59-73) -- randomRespawnCell, Heap::pickUp,
// Level::drop and Honeypot.ShatteredPot::movePot. Sample/CellEmitter/Speck
// are VFX/audio and are skipped. A -1 respawn cell loses the picked-up item,
// exactly like Java (pickUp happens before the check).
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
