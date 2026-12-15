// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.traps.
// BlazingTrap (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/traps/
//   BlazingTrap.java (64 lines)
//
// PORTED:
//   * the instance initializer (:40-43): color = ORANGE, shape = STARS;
//   * activate()'s PathFinder.buildDistanceMap(pos, not(solid), 2) flood
//     (:48);
//   * the reachable-cell walk (:49): Fire seeded with 1 on pit/water cells
//     and 5 elsewhere, GameScene.add()'s real half (Actor.add of the blob)
//     and the Mob-only HazardAssistTracker prolong.
//
// SKIPPED (pure VFX/audio, no headless state):
//   * CellEmitter.get(i).burst(FlameParticle.FACTORY, 5) (:56) -- the effects
//     package is unported;
//   * GameScene.add()'s sprite half (addBlobSprite) -- VFX; the blob itself is
//     added to the Actor scheduler and to Level::blobs exactly like Java;
//   * Sample.INSTANCE.play(Assets.Sounds.BURNING) (:62) -- audio only.
//
// LINK ANCHOR: Fire is named here only as a string (the registry key) and
// through Blob::seed, so this TU would otherwise reference no out-of-line
// Fire symbol. A static library would then drop Fire.cpp.obj and its
// SPD_REGISTER_CLASS initializer would never run -- exactly the
// ClassNotFoundException the registry lookup throws. The never-called
// volatile thunk kLinkFire supplies the missing reference, exactly like
// BurningTrap.cpp's.
//
// PathFinder::distance is read over its whole length, exactly like Java's
// `for (int i = 0; i < PathFinder.distance.length; i++)`; the flood was built
// for this level's size, so pit/water indices are in range.
//
// The class registers itself by hand in BlazingTrap.cpp, so the generated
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

class BlazingTrap : public Trap {
public:
	// Java's instance initializer (:40-43).
	BlazingTrap();

	// Java: @Override public void activate() (:46-63).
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
