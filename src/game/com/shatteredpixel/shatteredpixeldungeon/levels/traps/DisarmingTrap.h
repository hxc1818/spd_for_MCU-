// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.traps.
// DisarmingTrap (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/traps/
//   DisarmingTrap.java (117 lines)
//
// PORTED:
//   * the instance initializer (:43-46): color = RED, shape = LARGE_DOT;
//   * activate()'s heap branch up to the teleport (:50-60): the plain-HEAP
//     gate and the randomRespawnCell draw loop (with Java's exact condition,
//     which reads the heap at pos, not at the drawn cell);
//   * the Statue branch's dispatch (:74-75): a char on the trap cell whose
//     exact class name is Statue is told to die();
//   * the hero branch's search (:80-97): the flying gate, the equipped
//     weapon, and the 50-try distance-10..20 draw over
//     PathFinder.buildDistanceMap(pos, passable), including the early
//     `return` when no suitable cell was found.
//
// GUARDED (unported dependencies; the Java lines are named in the .cpp):
//   * the heap teleport itself (:61-71): Level::drop is a loud stub, and
//     GameScene.updateFog, Sample and CellEmitter are unported. Heap::pickUp
//     and Honeypot.ShatteredPot ARE ported, but the refusal happens BEFORE
//     Heap::pickUp(), so no item is lost silently (the TeleportationTrap
//     convention).
//   * the weapon teleport (:99-112): the unequip/quickslot steps are ported,
//     but Dungeon.level.drop is a loud stub and GameScene.updateFog, GLog,
//     Sample and CellEmitter are unported. The refusal happens before the
//     unequip so the hero keeps the weapon.
//
// STATUE IDENTITY: Char has no isInstanceOf() seam in this tree, so the
// branch compares javaClassName() exactly. ArmoredStatue (a Statue subclass
// in Java) therefore does not match; that is the documented -fno-rtti
// limitation, not a silent behaviour change for a plain Statue.
//
// A null Dungeon.level is Java's NPE at Dungeon.level.heaps; a null
// Dungeon.hero is Java's NPE at Dungeon.hero.pos. Both are raised as
// NullPointerException.
//
// The class registers itself by hand in DisarmingTrap.cpp, so the generated
// save registry drops its stub.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/Trap.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace traps {

class DisarmingTrap : public Trap {
public:
	// Java's instance initializer (:43-46).
	DisarmingTrap();

	// Java: @Override public void activate() (:48-116).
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
