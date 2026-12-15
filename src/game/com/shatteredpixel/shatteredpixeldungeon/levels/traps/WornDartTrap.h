// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.traps.
// WornDartTrap (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/traps/
//   WornDartTrap.java (125 lines)
//
// PORTED:
//   * the instance initializer (:42-48): color = GREY, shape = CROSSHAIR,
//     canBeHidden = false, avoidsClosedSpaces = true;
//   * activate()'s target selection (:52-103): the char standing on the trap
//     cell first, otherwise the closest living char a PROJECTILE Ballistica
//     can actually reach -- invisible chars counted at max range, the
//     view-distance cap (min 6, plus 0.5) and the Hero tie-break;
//   * the Mob-only HazardAssistTracker prolong;
//   * the dart damage Random.NormalIntRange(4, 8) - drRoll().
//
// BEHAVIOURAL REDESIGN (documented, the same class as Actor's
// single-threaded process):
//   Java wraps the body in an anonymous VFX-priority Actor so the missile
//   animation can pause the turn ("we handle this inside of a separate actor
//   as the trap may produce a visual effect we need to pause for", :50).
//   The headless port has no MissileSprite and no visual pause, so the
//   identical selection/damage state runs inline in activate(): the callback
//   body (damage, hero-death bookkeeping) is applied immediately instead of
//   after the animation. No state is lost or invented, and the target is
//   pinned with a Ref across the damage exactly like Java's local variable.
//
// SKIPPED (pure VFX, no headless state):
//   * MissileSprite.reset(...) and the dart animation (:77-100);
//   * Sample.INSTANCE.play(Assets.Sounds.HIT) (:101);
//   * finalTarget.sprite.bloodBurstA / flash (:102-103).
//
// GUARDED (unported dependencies, loud):
//   * the hero-death branch (target == Dungeon.hero && !isAlive, :88-93):
//     Dungeon.fail(), GLog.n(Messages.get(this, "ondeath")) and
//     Badges.validateDeathFromFriendlyMagic() are unported. When the branch
//     is reached the port refuses loudly instead of losing the death
//     bookkeeping.
//   * Dungeon.level is dereferenced directly by Java (viewDistance,
//     trueDistance, heroFOV); a null level is Java's NPE, raised loudly.
//   * heroFOV[pos] / heroFOV[target.pos] are unchecked Java array reads; an
//     out-of-range cell is ArrayIndexOutOfBoundsException, raised loudly.
//
// The class registers itself by hand in WornDartTrap.cpp, so the generated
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

class WornDartTrap : public Trap {
public:
	// Java's instance initializer (:42-48).
	WornDartTrap();

	// Java: @Override public void activate() (:50-124).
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
