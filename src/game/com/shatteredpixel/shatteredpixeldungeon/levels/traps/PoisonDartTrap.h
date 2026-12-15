// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.traps.
// PoisonDartTrap (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/traps/
//   PoisonDartTrap.java (148 lines)
//
// PORTED:
//   * the instance initializer (:43-49): color = GREEN, shape = CROSSHAIR,
//     canBeHidden = false, avoidsClosedSpaces = true;
//   * poisonAmount() (:51-53): 9 + Math.round(2 * scalingDepth() / 3f);
//   * canTarget(Char) (:55-57): true in the base class (TenguDartTrap, not
//     ported, overrides it);
//   * activate()'s target selection (:60-121): the char on the trap cell when
//     canTarget() accepts it, otherwise the closest living, targetable char a
//     PROJECTILE Ballistica can reach -- invisible chars counted at max
//     range, the view-distance cap (min 6, plus 0.5) and the Hero tie-break;
//   * the Mob-only HazardAssistTracker prolong;
//   * the dart damage Random.NormalIntRange(4, 8) - drRoll();
//   * the depth-10 Tengu bookkeeping (Statistics.qualifiedForBossChallengeBadge
//     = false; bossScores[1] -= 100), which IS ported state;
//   * Poison.set(poisonAmount()) on the target.
//
// BEHAVIOURAL REDESIGN (documented, the same class as Actor's
// single-threaded process):
//   Java wraps the body in an anonymous VFX-priority Actor so the missile
//   animation can pause the turn ("we handle this inside of a separate actor
//   as the trap may produce a visual effect we need to pause for", :58).
//   The headless port has no MissileSprite and no visual pause, so the
//   identical selection/damage state runs inline in activate(): the callback
//   body (damage, hero bookkeeping, poison) is applied immediately instead of
//   after the animation. The target is pinned with a Ref across the damage,
//   exactly like Java's local variable.
//
// SKIPPED (pure VFX, no headless state):
//   * MissileSprite.reset(...) and the dart animation (:96-119);
//   * Sample.INSTANCE.play(Assets.Sounds.HIT) (:115);
//   * finalTarget.sprite.bloodBurstA / flash (:116-117).
//
// GUARDED (unported dependencies, loud):
//   * the hero branch's death bookkeeping (:102-110): Dungeon.fail(),
//     GLog.n(Messages.get(this, "ondeath")) and
//     Badges.validateDeathFromFriendlyMagic() are unported. When the branch
//     is reached the port refuses loudly instead of losing it. The depth-10
//     Statistics writes just before it are real and are kept.
//   * Dungeon.level is dereferenced directly by Java (viewDistance,
//     trueDistance, heroFOV); a null level is Java's NPE, raised loudly.
//   * heroFOV[pos] / heroFOV[target.pos] are unchecked Java array reads; an
//     out-of-range cell is ArrayIndexOutOfBoundsException, raised loudly.
//   * bossScores[1] is an unchecked Java array write; a short vector is
//     ArrayIndexOutOfBoundsException, raised loudly.
//
// REPRESENTATION: Java's canTarget(Char ch) takes a possibly-null Char; both
// Java call sites have already null-checked, so the port takes Char&.
//
// The class registers itself by hand in PoisonDartTrap.cpp, so the generated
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

class PoisonDartTrap : public Trap {
public:
	// Java's instance initializer (:43-49).
	PoisonDartTrap();

	// Java: @Override public void activate() (:59-147).
	void activate() override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;

protected:
	// Java: protected int poisonAmount() (:51-53). Virtual like every Java
	// method; TenguDartTrap's family may override it.
	virtual int poisonAmount();

	// Java: protected boolean canTarget( Char ch ) (:55-57).
	virtual bool canTarget(actors::Char& ch);
};

}  // namespace traps
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
