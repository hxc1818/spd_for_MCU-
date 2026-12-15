// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.traps.
// RockfallTrap (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/traps/
//   RockfallTrap.java (122 lines)
//
// PORTED:
//   * the instance initializer (:49-55): color = GREY, shape = DIAMOND,
//     canBeHidden = false and avoidsClosedSpaces = true;
//   * activate()'s rock-cell selection (:60-86):
//       - `onGround` is `Dungeon.level.traps.get(pos) == this`, i.e. whether
//         the trap is really in the world or only spawned for its effect;
//       - when the level is a RegularLevel, the room containing pos supplies
//         the cells (r.getPoints(), keeping non-solid cells); otherwise the
//         distance-2 flood from pos does (the 5x5 fallback);
//   * the per-cell effect (:89-113): the heroFOV read, the Mob hazard tracker,
//     Random.NormalIntRange(5+scalingDepth(), 10+scalingDepth()*2) minus
//     drRoll() (clamped at 0), Char::damage(damage, this), and Paralysis
//     prolong when the char is still active.
//
// `Dungeon.level instanceof RegularLevel` has no RTTI: Level::asRegularLevel()
// is the port's asX() seam (RegularLevel overrides it to return itself), and
// the resulting pointer is used for the room(pos) call.
//
// GUARDED (unported dependencies; the Java lines are named in the .cpp):
//   * the death tail (:108-112): Dungeon.fail(this), GLog.n(...) and the two
//     Badges validators are unported. It is reached only when a char died and
//     it was the hero, so the port refuses exactly there.
//
// SKIPPED (pure VFX/audio, no headless state):
//   * CellEmitter/Speck.ROCK (:92), PixelScene.shake and Sample.ROCKS
//     (:116-119) -- effects/audio; the heroFOV reads that guard them stay.
//
// LINK ANCHOR: Paralysis is named here only through Buff::prolong's template
// argument and a string, so this TU would otherwise reference no out-of-line
// Paralysis symbol. A static library would then drop Paralysis.cpp.obj and its
// SPD_REGISTER_CLASS initializer would never run -- exactly the
// ClassNotFoundException the registry lookup throws. The never-called volatile
// thunk kLinkParalysis supplies the missing reference, exactly like
// Electricity.cpp's kLinkParalysis.
//
// The class registers itself by hand in RockfallTrap.cpp, so the generated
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

class RockfallTrap : public Trap {
public:
	// Java's instance initializer (:49-55).
	RockfallTrap();

	// Java: @Override public void activate() (:57-121).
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
