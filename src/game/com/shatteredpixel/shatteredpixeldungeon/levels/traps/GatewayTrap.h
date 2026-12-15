// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.traps.
// GatewayTrap (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/traps/
//   GatewayTrap.java (164 lines)
//
// PORTED:
//   * the instance initializer (:45-51): color = TEAL, shape = CROSSHAIR,
//     disarmedByActivation = false, avoidsClosedSpaces = true;
//   * the persistent private telePos field (:53) and its save keys:
//     storeInBundle()/restoreFromBundle() write/read "tele_pos" over the base
//     Trap keys (:151-163);
//   * the first half of activate() (:58-84) over the ported world: the
//     NEIGHBOURS9 scan, ScrollOfTeleportation.teleportChar(ch) and, on
//     success, the Mob HUNTING -> WANDERING reset with HazardAssistTracker,
//     then telePos = ch.pos and the break (:62-69);
//   * the second half of activate() (:86-147) as far as the ported world goes:
//     the NEIGHBOURS8 passable/no-char collection, Random.shuffle, the
//     telePos prepend, the openSpace large-char collection, the NEIGHBOURS9
//     scan for IMMOVABLE/LARGE chars, the remove-by-value of the chosen cell
//     and ScrollOfTeleportation.teleportToLocation(ch, newPos) with its Mob
//     HUNTING -> WANDERING reset;
//   * the class identity and Messages chain;
//   * SPD_REGISTER_CLASS for the registry.
//
// GUARDED (unported dependencies; each site in the .cpp names its Java lines):
//   * the plain-HEAP branches (:71-81, :136-145): Heap::pickUp() and
//     Honeypot.ShatteredPot ARE ported, but Level::drop is a loud stub and
//     Sample/CellEmitter/Speck are unported. The refusal happens BEFORE
//     pickUp() mutates the heap, so an item is never lost silently.
//
// When telePos == -1 and the nine cells hold no char and no plain heap,
// activate() is a clean no-op -- exactly Java's behaviour, and the state the
// tests exercise. A restored telePos != -1 runs the position-collection half
// without touching a char or heap.
//
// Java indexes the boolean[] arrays unchecked; an out-of-range cell is
// ArrayIndexOutOfBoundsException there, and the port reproduces it explicitly
// (a std::vector index would be undefined behaviour instead).
//
// The class registers itself by hand in GatewayTrap.cpp, so the generated save
// registry drops its stub.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/Trap.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace traps {

class GatewayTrap : public Trap {
public:
	// Java's instance initializer (:45-51).
	GatewayTrap();

	// Java: @Override public void activate() (:55-149).
	void activate() override;

	// Java: storeInBundle(Bundle) (:153-157) / restoreFromBundle(Bundle)
	// (:159-163). The extra key is "tele_pos".
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;

private:
	// Java: private int telePos = -1; (:53)
	int telePos = -1;
};

}  // namespace traps
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
