// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.traps.
// GnollRockfallTrap (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/traps/
//   GnollRockfallTrap.java (118 lines)
//
// A RockfallTrap variant used by the gnoll geometer: it drops rocks in a 5x5
// grid around itself (distance-2 flood over non-solid cells), skips cells next
// to a barricade on a MiningLevel, damages chars with a lighter armour-piercing
// hit, paralyses them, and on a MiningLevel can turn empty cells into boulders.
//
// PORTED:
//   * the rock-cell selection (:55-72), including the MiningLevel barricade
//     filter;
//   * the per-cell effect (:75-109): heroFOV, the Mob hazard tracker, the
//     6..12 random damage (no drRoll), Char::damage, the GnollGuard 10 vs 3
//     paralysis, the hero-death tail, and the empty-cell boulder roll.
//
// -fno-rtti SEAMS (exact dotted names, no headers for the unported classes):
//   * `Dungeon.level instanceof MiningLevel` (:61, :102) -- MiningLevel is not
//     ported, so the level's javaClassName() is compared;
//   * `ch instanceof GnollGeomancer` (:84) -- GnollGeomancer is not ported;
//   * `ch instanceof GnollGuard` (:94) -- GnollGuard is not ported.
//   When those classes land their javaClassName() is exactly the string used
//   here, so the checks start matching real instances.
//
// GUARDED (unported dependencies; the Java lines are named in the .cpp):
//   * the hero-death tail (:96-100): Dungeon.fail, GLog and the Badges
//     validator are unported, so it refuses exactly there.
//
// SKIPPED (pure VFX/audio, no headless state):
//   * CellEmitter/Speck.ROCK (:78), PixelScene.shake and Sample.ROCKS
//     (:111-114) -- the heroFOV reads that guard them stay.
//
// LINK ANCHOR: Paralysis is named only through Buff::prolong's template
// argument and a string, so a never-called volatile thunk keeps Paralysis's TU
// (and its registration) in a static link -- the RockfallTrap pattern.
//
// The class registers itself by hand in GnollRockfallTrap.cpp, so the
// generated save registry drops its stub.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/RockfallTrap.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace traps {

class GnollRockfallTrap : public RockfallTrap {
public:
	// Java: @Override public void activate() (:52-116).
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
