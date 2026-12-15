// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.traps.
// ExplosiveTrap (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/traps/
//   ExplosiveTrap.java (54 lines)
//
// PORTED:
//   * the instance initializer (:34-37): color = ORANGE, shape = DIAMOND;
//   * activate()'s NEIGHBOURS9 scan (:42-46): every Mob on a neighbouring cell
//     (or the trap cell) gets Trap.HazardAssistTracker;
//   * the destructive body of `new Bomb().explode(pos)` (:48): see the BOMB
//     note below;
//   * the class identity and Messages chain;
//   * SPD_REGISTER_CLASS for the registry.
//
// BOMB: Bomb is NOT ported, so ExplosiveTrap.cpp reproduces the destructive
// half of Bomb.explode() for a plain Bomb (explodesDestructively() == true,
// explosionRange() == 1) with the ported world:
//   * explodable = not(solid) or flamable, then the limit-1 distance map;
//   * affected cells and chars collected from that map;
//   * flamable terrain is destroyed (Level::destroy + GameScene.updateMap);
//   * heaps on affected cells explode (Heap::explode);
//   * affected chars take NormalIntRange(4 + scalingDepth,
//     12 + 3*scalingDepth) minus drRoll(), as a Bomb-sourced hit;
//   * Dungeon.observe() when terrain changed.
// The VFX/audio (blast and smoke particles, the sound) are skipped, and the
// hero-death tail (Badges, GLog, Dungeon.fail) is a loud refusal exactly where
// Java would run it.
//
// GUARDED (unported dependencies; the .cpp names the Java lines):
//   * `reclaimed && !Dungeon.hero.isAlive()` -> Badges.validateDeathFrom
//     FriendlyMagic() (:49-51);
//   * the explosion's hero-death tail -> Badges/GLog/Dungeon.fail.
//
// Java indexes Dungeon.level.heroFOV/flamable unchecked; the port only reads
// the arrays through indices the distance map guarantees are in range.
//
// The class registers itself by hand in ExplosiveTrap.cpp, so the generated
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

class ExplosiveTrap : public Trap {
public:
	// Java's instance initializer (:34-37).
	ExplosiveTrap();

	// Java: @Override public void activate() (:39-52).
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
