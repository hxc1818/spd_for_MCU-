// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.traps.
// WeakeningTrap (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/traps/
//   WeakeningTrap.java (58 lines)
//
// PORTED:
//   * the instance initializer (:35-38): color = GREEN, shape = WAVES;
//   * activate()'s Char lookup (:46);
//   * the BOSS/MINIBOSS half-duration prolong followed by the universal
//     3x-duration prolong (:48-52), both Weakness -- a ported buff;
//   * the Mob-only HazardAssistTracker prolong (:53-55).
//
// SKIPPED (pure VFX, no headless state):
//   * CellEmitter.get(pos).burst(ShadowParticle.UP, 5) (:42-44) under
//     heroFOV[pos] -- the effects package is unported.
//
// LINK ANCHOR: Weakness is named here only as a string (the registry key
// Buff::prolong takes) and through its compile-time DURATION, so this TU would
// otherwise reference no out-of-line Weakness symbol. A static library would
// then drop Weakness.cpp.obj and its SPD_REGISTER_CLASS initializer would
// never run -- exactly the ClassNotFoundException the registry lookup throws.
// The never-called volatile thunk kLinkWeakness supplies the missing
// reference, exactly like GrippingTrap.cpp's kLinkCripple.
//
// The class registers itself by hand in WeakeningTrap.cpp, so the generated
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

class WeakeningTrap : public Trap {
public:
	// Java's instance initializer (:35-38).
	WeakeningTrap();

	// Java: @Override public void activate() (:40-57).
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
