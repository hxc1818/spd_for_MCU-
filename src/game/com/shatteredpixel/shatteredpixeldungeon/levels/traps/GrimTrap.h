// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.traps.
// GrimTrap (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/traps/
//   GrimTrap.java (142 lines)
//
// PORTED:
//   * the instance initializer (:44-50): color = GREY, shape = LARGE_DOT,
//     canBeHidden = false and avoidsClosedSpaces = true;
//   * the body of the anonymous VFX-priority Actor's act() (:63-137),
//     including Actor.remove(this):
//       - target selection: the char on pos, else the closest living char a
//         PROJECTILE Ballistica can actually reach, with invisible chars
//         counted at max range and Java's exact tie-break
//         (`target instanceof Hero`, where target is the previously selected
//         char);
//       - the Mob hazard tracker;
//       - int damage = Math.round(HT/2f + HP/2f), capped at 90% of HT for the
//         hero;
//       - the two heroFOV reads, then Char::damage.
//   * name()/desc() through Trap's Messages lookup.
//
// INLINE, NOT SCHEDULED: Java wraps the body in `Actor.add(new Actor() {
// ... })` so the missile animation can play before the damage lands. The
// headless port has no missile (MagicMissile is unported VFX), so there is
// nothing to pause for and the body runs directly inside activate(); the
// Actor.add/remove/next scheduling has no game state of its own.
//
// GUARDED (unported dependencies; the Java lines are named in the .cpp):
//   * the hero-death tail inside the visible branch (:113-120): Sample, the
//     Badges validators, Dungeon.fail and GLog are unported. It is reached
//     only when the hero died from the blast, so the port refuses exactly
//     there. The invisible branch (:129-132) never touches them.
//
// SKIPPED (pure VFX/audio, no headless state):
//   * MagicMissile/SHADOW, DungeonTilemap, ShadowParticle bursts (:104-127),
//     the CURSED/BURNING sounds, and the no-target CellEmitter (:134-135).
//
// LINK ANCHOR: none beyond Trap itself -- HazardAssistTracker lives in
// Trap.cpp, which this file's base class already keeps in the link.
//
// The class registers itself by hand in GrimTrap.cpp, so the generated save
// registry drops its stub.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/Trap.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace traps {

class GrimTrap : public Trap {
public:
	// Java's instance initializer (:44-50).
	GrimTrap();

	// Java: @Override public void activate() (:52-141).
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
