// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.traps.
// BurningTrap (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/traps/
//   BurningTrap.java (58 lines)
//
// PORTED:
//   * the instance initializer (:38-41): color = ORANGE, shape = DOTS;
//   * activate()'s NEIGHBOURS9 walk (:44-55): the solid gate, the Fire blob
//     seed (Blob.seed(pos+i, 2, Fire.class)) and GameScene.add()'s real half
//     -- Actor.add() of the blob -- plus the Mob-only HazardAssistTracker
//     prolong.
//
// IMPORTANT: this trap ignites the FIRE BLOB (actors/blobs/Fire), not the
// Burning buff. The Burning buff is a separate class and is not part of this
// port.
//
// SKIPPED:
//   * CellEmitter.get(pos+i).burst(FlameParticle.FACTORY, 5) (:49) -- the
//     effects package is unported; pure VFX, no headless state;
//   * GameScene.add()'s sprite half (addBlobSprite) -- VFX; the blob itself
//     is added to the Actor scheduler and to Level::blobs exactly like Java;
//   * Sample.INSTANCE.play(Assets.Sounds.BURNING) (:56) -- audio only.
//
// LINK ANCHOR: Fire is named here only as a string (the registry key) and
// through Blob::seed, so this TU would otherwise reference no out-of-line
// Fire symbol. A static library would then drop Fire.cpp.obj and its
// SPD_REGISTER_CLASS initializer would never run, which is exactly the
// ClassNotFoundException the registry lookup throws. The never-called
// volatile thunk kLinkFire supplies the missing reference, exactly like
// GrippingTrap.cpp's kLinkCripple.
//
// Java indexes boolean[] solid[pos + i] unchecked; an out-of-range cell is
// ArrayIndexOutOfBoundsException there, and the port reproduces it explicitly
// (a std::vector index would be undefined behaviour instead).
//
// The class registers itself by hand in BurningTrap.cpp, so the generated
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

class BurningTrap : public Trap {
public:
	// Java's instance initializer (:38-41).
	BurningTrap();

	// Java: @Override public void activate() (:43-57).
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
