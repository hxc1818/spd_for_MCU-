// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.traps.
// FlashingTrap (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/traps/
//   FlashingTrap.java (71 lines)
//
// PORTED:
//   * the instance initializer (:38-44): color = GREY, shape = STARS,
//     disarmedByActivation = false (it can fire many times) and
//     avoidsClosedSpaces = true;
//   * activate()'s Char lookup (:49);
//   * the damage formula Math.max(0, (4 + scalingDepth()/2) - drRoll()/2)
//     (:52), with the integer divisions Java performs;
//   * Bleeding.set(damage), Blindness prolong and Cripple prolong
//     (:53-55), all ported buffs;
//   * the Mob-only block (:57-61): HazardAssistTracker prolong, the
//     HUNTING -> WANDERING state reset and beckon(randomDestination(c));
//   * the heroFOV flash (:64-67): GameScene::flash is ported (the M1 visual
//     seam) and is called with Java's 0x80FFFFFF.
//
// SKIPPED (pure VFX/audio, no headless state):
//   * Sample.INSTANCE.play(Assets.Sounds.BLAST) (:66) -- audio only.
//
// `c instanceof Mob` uses Char::asHero() == nullptr: Hero and Mob are the
// only direct Char subclasses in the Java tree and Hero has none, so on a
// non-null Char that is exactly "not a Hero". The subsequent `(Mob)c` cast is
// then the matching downcast (static_cast, no RTTI), and Mob.h is complete
// here so state/HUNTING/WANDERING/beckon are reachable.
//
// LINK ANCHOR: Blindness and Cripple are named here only as strings (the
// registry keys Buff::prolong takes) and through their compile-time
// DURATIONs, so this TU would otherwise reference no out-of-line symbol of
// either. A static library would then drop Blindness.cpp.obj / Cripple.cpp.obj
// and their SPD_REGISTER_CLASS initializers would never run -- exactly the
// ClassNotFoundException the registry lookup throws. The never-called volatile
// thunks kLinkBlindness/kLinkCripple supply the missing references, exactly
// like GrippingTrap.cpp's kLinkCripple. Bleeding needs no anchor: the port
// calls its out-of-line set().
//
// The class registers itself by hand in FlashingTrap.cpp, so the generated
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

class FlashingTrap : public Trap {
public:
	// Java's instance initializer (:38-44).
	FlashingTrap();

	// Java: @Override public void activate() (:46-69).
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
