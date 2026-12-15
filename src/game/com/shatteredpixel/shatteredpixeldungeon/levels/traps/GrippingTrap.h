// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.traps.
// GrippingTrap (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/traps/
//   GrippingTrap.java (60 lines)
//
// PORTED:
//   * the instance initializer (:34-40): color = GREY, shape = DOTS,
//     disarmedByActivation = false (it can fire many times) and
//     avoidsClosedSpaces = true;
//   * activate()'s Char lookup and flying gate (:45-47);
//   * the Mob-only HazardAssistTracker prolong (:48-50);
//   * the damage formula Math.max(0, (2 + scalingDepth()/2) - drRoll()/2)
//     (:51);
//   * Bleeding.set(damage) and Cripple prolong (:52-53), both ported buffs;
//   * name()/desc() through Trap's Messages lookup.
//
// `c instanceof Mob` has no direct -fno-rtti stand-in on Char, but it does not
// need one: Hero and Mob are the ONLY direct Char subclasses in the Java tree
// (Hero.java:121, Mob.java:47), Hero has no subclasses, so for a non-null Char
// the test is exactly "not a Hero" -- Char::asHero() == nullptr, the existing
// hierarchy seam (Char.h). Every Mob is of course not a Hero.
//
// SKIPPED (pure VFX, no headless state):
//   * Wound.hit(c) / Wound.hit(pos) (:54/:56). The effects package is
//     unported; this is rendering only, skipped with a comment exactly like
//     CausticSlime's enemy.sprite.burst.
//
// Buff::prolong/affect take a Ref<Char> (Char is Ref-owned). A Char with no
// shared owner refuses with IllegalStateException rather than hitting
// bad_weak_ptr, the Guard.cpp convention.
//
// The class registers itself by hand in GrippingTrap.cpp, so the generated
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

class GrippingTrap : public Trap {
public:
	// Java's instance initializer (:34-40).
	GrippingTrap();

	// Java: @Override public void activate() (:42-59).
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
