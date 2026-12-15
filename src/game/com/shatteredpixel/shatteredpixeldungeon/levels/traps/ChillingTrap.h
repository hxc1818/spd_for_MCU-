// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.traps.
// ChillingTrap (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/traps/
//   ChillingTrap.java (59 lines)
//
// PORTED:
//   * the instance initializer (:38-41): color = WHITE, shape = DOTS;
//   * activate()'s NEIGHBOURS9 walk (:50-57): every non-solid neighbour gets
//     Blob.seed(pos+i, 10, Freezing.class) followed by GameScene.add()'s real
//     half (Actor.add of the blob) and the Mob-only HazardAssistTracker
//     prolong.
//
// SKIPPED (pure VFX/audio, no headless state):
//   * Splash.at(pos, 0xFFB2D6FF, 5) (:46) -- the effects package is unported;
//     the heroFOV read that guards it stays (Trap.cpp's unchecked-access rule);
//   * Sample.INSTANCE.play(Assets.Sounds.SHATTER) (:47) -- audio only;
//   * GameScene.add()'s sprite half (addBlobSprite) -- VFX.
//
// The Freezing blob itself is the already-ported Wave 21 Freezing: this trap
// only seeds it, it never re-implements the field update.
//
// LINK ANCHOR: Freezing is named here only as a string (the registry key) and
// through Blob::seed, so this TU would otherwise reference no out-of-line
// Freezing symbol. A static library would then drop Freezing.cpp.obj and its
// SPD_REGISTER_CLASS initializer would never run -- exactly the
// ClassNotFoundException the registry lookup throws. The never-called
// volatile thunk kLinkFreezing supplies the missing reference, exactly like
// ToxicTrap.cpp's kLinkToxicGas.
//
// The class registers itself by hand in ChillingTrap.cpp, so the generated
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

class ChillingTrap : public Trap {
public:
	// Java's instance initializer (:38-41).
	ChillingTrap();

	// Java: @Override public void activate() (:43-58).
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
