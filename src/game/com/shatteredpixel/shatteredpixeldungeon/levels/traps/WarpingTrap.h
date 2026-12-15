// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.traps.
// WarpingTrap (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/traps/
//   WarpingTrap.java (48 lines)
//
// WarpingTrap extends TeleportationTrap, exactly like Java.
//
// PORTED:
//   * the instance initializer (:30-33): color = TEAL, shape = STARS
//     (overwriting the TEAL/DOTS its TeleportationTrap super constructor set);
//   * activate()'s proximity wipe (:37-40): when Dungeon.hero is at distance
//     <= 1 from pos, Dungeon.level.visited and .mapped are both set false
//     (BArray.setFalse);
//   * super.activate() -- TeleportationTrap's ported structure, with its
//     documented refusals for chars and plain heaps;
//   * Dungeon.observe() (:45) -- ported as a loud stub (and a test hook);
//     the port calls it for real.
//
// SKIPPED (rendering only, no headless state):
//   * GameScene.updateFog() (:44) -- redraws the fog overlay.
//
// A null Dungeon.level or Dungeon.hero is Java's NullPointerException and is
// raised as such.
//
// The class registers itself by hand in WarpingTrap.cpp, so the generated
// save registry drops its stub.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/TeleportationTrap.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace traps {

class WarpingTrap : public TeleportationTrap {
public:
	// Java's instance initializer (:30-33).
	WarpingTrap();

	// Java: @Override public void activate() (:35-47).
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
