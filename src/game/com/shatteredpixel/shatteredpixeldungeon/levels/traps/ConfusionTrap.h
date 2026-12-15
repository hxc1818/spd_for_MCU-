// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.traps.
// ConfusionTrap (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/traps/
//   ConfusionTrap.java (54 lines)
//
// PORTED:
//   * the instance initializer (:37-40): color = TEAL, shape = GRILL;
//   * activate()'s gas seed (:44): Blob.seed(pos, 300 + 20 * scalingDepth(),
//     ConfusionGas.class) followed by GameScene.add()'s real half (Actor.add
//     of the blob);
//   * the NEIGHBOURS9 walk (:47-51): the Char lookup and the Mob-only
//     HazardAssistTracker prolong.
//
// SKIPPED:
//   * GameScene.add()'s sprite half (addBlobSprite) -- VFX, no headless
//     state; the blob itself is added to the Actor scheduler and to
//     Level::blobs exactly like Java;
//   * Sample.INSTANCE.play(Assets.Sounds.GAS) (:45) -- audio only.
//
// The ConfusionGas behaviour is the already-ported Wave 21 ConfusionGas: this
// trap only seeds it, it never re-implements the field update.
//
// LINK ANCHOR: ConfusionGas is named here only as a string (the registry key)
// and through Blob::seed, so this TU would otherwise reference no out-of-line
// ConfusionGas symbol. A static library would then drop ConfusionGas.cpp.obj
// and its SPD_REGISTER_CLASS initializer would never run -- exactly the
// ClassNotFoundException the registry lookup throws. The never-called
// volatile thunk kLinkConfusionGas supplies the missing reference, exactly
// like ToxicTrap.cpp's kLinkToxicGas.
//
// The class registers itself by hand in ConfusionTrap.cpp, so the generated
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

class ConfusionTrap : public Trap {
public:
	// Java's instance initializer (:37-40).
	ConfusionTrap();

	// Java: @Override public void activate() (:42-53).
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
