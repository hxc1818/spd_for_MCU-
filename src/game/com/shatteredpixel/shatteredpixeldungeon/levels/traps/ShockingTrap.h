// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.traps.
// ShockingTrap (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/traps/
//   ShockingTrap.java (59 lines)
//
// PORTED:
//   * the instance initializer (:37-40): color = YELLOW, shape = DOTS;
//   * activate()'s NEIGHBOURS9 walk (:49-56): every non-solid neighbour gets
//     Blob.seed(pos+i, 10, Electricity.class) followed by GameScene.add()'s
//     real half (Actor.add of the blob), and every Mob on one of the nine
//     cells gets the Trap.HazardAssistTracker prolong. The solid gate and the
//     char check are independent, exactly like Java (a Mob on a solid cell
//     still gets the tracker).
//
// SKIPPED (pure VFX/audio, no headless state):
//   * Sample.INSTANCE.play(Assets.Sounds.LIGHTNING) (:46) -- audio only; the
//     heroFOV read that guards it stays (Trap.cpp's unchecked-access rule);
//   * GameScene.add()'s sprite half (addBlobSprite) -- VFX.
//
// The Electricity blob itself is the already-ported blob: this trap only
// seeds it, it never re-implements the field update.
//
// LINK ANCHOR: Electricity is named here only as a string (the registry key),
// so this TU would otherwise reference no out-of-line Electricity symbol. A
// static library would then drop Electricity.cpp.obj and its
// SPD_REGISTER_CLASS initializer would never run -- exactly the
// ClassNotFoundException the registry lookup throws. The never-called volatile
// thunk kLinkElectricity supplies the missing reference, exactly like
// ChillingTrap.cpp's kLinkFreezing.
//
// The class registers itself by hand in ShockingTrap.cpp, so the generated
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

class ShockingTrap : public Trap {
public:
	// Java's instance initializer (:37-40).
	ShockingTrap();

	// Java: @Override public void activate() (:42-57).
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
