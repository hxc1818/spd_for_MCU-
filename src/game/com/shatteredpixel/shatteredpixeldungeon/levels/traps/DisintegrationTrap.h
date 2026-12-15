// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.traps.
// DisintegrationTrap (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/traps/
//   DisintegrationTrap.java (104 lines)
//
// PORTED:
//   * the instance initializer (:44-50): color = VIOLET, shape = CROSSHAIR,
//     canBeHidden = false, avoidsClosedSpaces = true;
//   * activate()'s target selection (:54-77): the char standing on the trap
//     cell first, otherwise the closest living char a PROJECTILE Ballistica
//     can actually reach -- invisible chars counted at max range, the
//     view-distance cap (min 6, plus 0.5) and the Hero tie-break;
//   * the heap explosion on the trap cell (:79-80);
//   * the Mob-only HazardAssistTracker prolong (:83-85);
//   * the damage Random.NormalIntRange(30, 50) + scalingDepth() (:91).
//
// SKIPPED (pure VFX/audio, no headless state):
//   * the heroFOV beam and both Sample.INSTANCE.play(Assets.Sounds.RAY)
//     calls (:86-90) -- Beam, DungeonTilemap and the sound layer are
//     unported; the branch only produces visuals.
//
// GUARDED (unported dependencies, loud):
//   * the hero-death branch (target == Dungeon.hero && !isAlive, :92-100):
//     Badges.validateDeathFromGrimOrDisintTrap(), Dungeon.fail(this),
//     GLog.n(Messages.get(this, "ondeath")) and
//     Badges.validateDeathFromFriendlyMagic() are unported. The port refuses
//     loudly instead of losing the death bookkeeping (WornDartTrap's policy).
//   * Dungeon.level is dereferenced directly by Java (viewDistance,
//     trueDistance, heaps, heroFOV); a null level is Java's NPE, raised
//     loudly.
//   * heroFOV[pos] / heroFOV[target.pos] are unchecked Java array reads; an
//     out-of-range cell is ArrayIndexOutOfBoundsException, raised loudly.
//
// The class registers itself by hand in DisintegrationTrap.cpp, so the
// generated save registry drops its stub.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/Trap.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace traps {

class DisintegrationTrap : public Trap {
public:
	// Java's instance initializer (:44-50).
	DisintegrationTrap();

	// Java: @Override public void activate() (:52-103).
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
