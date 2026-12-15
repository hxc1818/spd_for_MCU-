// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.traps.
// ToxicTrap (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/traps/
//   ToxicTrap.java (54 lines)
//
// PORTED:
//   * the instance initializer (:34-38): color = GREEN, shape = GRILL;
//   * activate()'s gas seed (:41): Blob.seed(pos, 300 + 20 * scalingDepth(),
//     ToxicGas.class), followed by GameScene.add()'s real half -- Actor.add()
//     of the blob;
//   * the NEIGHBOURS9 walk (:45-49): the Char lookup and the Mob-only
//     HazardAssistTracker prolong.
//
// SKIPPED:
//   * GameScene.add()'s sprite half (addBlobSprite) -- VFX, no headless
//     state; the blob itself is added to the Actor scheduler and to
//     Level::blobs exactly like Java;
//   * Sample.INSTANCE.play(Assets.Sounds.GAS) (:42) -- audio only.
//
// LINK ANCHOR: ToxicGas is named here only as a string (the registry key)
// and through Blob::seed, so this TU would otherwise reference no
// out-of-line ToxicGas symbol. A static library would then drop
// ToxicGas.cpp.obj and its SPD_REGISTER_CLASS initializer would never run,
// which is exactly the ClassNotFoundException the registry lookup throws.
// The never-called volatile thunk kLinkToxicGas supplies the missing
// reference, exactly like GrippingTrap.cpp's kLinkCripple.
//
// The class registers itself by hand in ToxicTrap.cpp, so the generated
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

class ToxicTrap : public Trap {
public:
	// Java's instance initializer (:34-38).
	ToxicTrap();

	// Java: @Override public void activate() (:40-53).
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
