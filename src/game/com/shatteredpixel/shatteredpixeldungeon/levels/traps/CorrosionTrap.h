// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.traps.
// CorrosionTrap (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/traps/
//   CorrosionTrap.java (58 lines)
//
// PORTED:
//   * the instance initializer (:36-39): color = GREY, shape = GRILL;
//   * activate()'s gas seed (:44): Blob.seed(pos, 80 + 5 * scalingDepth(),
//     CorrosiveGas.class), the checkcast to CorrosiveGas Java's generic return
//     performs, and setStrength(1 + scalingDepth()/4) (:47);
//   * the NEIGHBOURS9 walk (:49-53): the Char lookup and the Mob-only
//     HazardAssistTracker prolong;
//   * GameScene.add()'s real half (:55) -- Actor.add of the blob.
//
// SKIPPED:
//   * GameScene.add()'s sprite half (addBlobSprite) -- VFX, no headless
//     state; the blob itself is added to the Actor scheduler and to
//     Level::blobs exactly like Java;
//   * Sample.INSTANCE.play(Assets.Sounds.GAS) (:45) -- audio only.
//
// The CorrosiveGas behaviour is the already-ported Wave 21 CorrosiveGas: this
// trap only seeds and configures it, it never re-implements the field update.
//
// LINK ANCHOR: even though setStrength() is an out-of-line CorrosiveGas call,
// the never-called volatile thunk kLinkCorrosiveGas is kept here exactly like
// the sibling gas traps keep theirs: it names the blob's constructor so a
// future rewrite that stops calling an out-of-line member cannot silently drop
// CorrosiveGas.cpp.obj and its SPD_REGISTER_CLASS initializer.
//
// The class registers itself by hand in CorrosionTrap.cpp, so the generated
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

class CorrosionTrap : public Trap {
public:
	// Java's instance initializer (:36-39).
	CorrosionTrap();

	// Java: @Override public void activate() (:41-57).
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
