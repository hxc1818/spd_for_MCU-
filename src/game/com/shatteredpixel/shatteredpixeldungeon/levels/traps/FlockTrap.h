// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.traps.FlockTrap (SPN
// v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/traps/
//   FlockTrap.java (85 lines)
//
// WHAT THIS IS: the white wave trap that fills every open cell within two
// steps of itself with short-lived sheep.
//
// PORTED:
//   * the instance initializer (:42-45): color = WHITE, shape = WAVES;
//   * activate() (:49-83): the PathFinder distance map (limit 2), the spawn
//     point collection, the per-cell sheep spawn (initialize(6), pos,
//     GameScene.add bookkeeping, trap trigger, occupyCell) and the
//     HazardAssistTracker prolong on a mob that already stands there.
//
// SEAMS / SKIPPED (documented at each site in the .cpp):
//   * CellEmitter/Speck wool burst and Sample/Assets audio are pure VFX/audio
//     with no headless state;
//   * GameScene.add(Mob) is not in the M1 GameScene port: its scheduler half
//     is reproduced exactly as Ghoul.cpp does (Dungeon.level.mobs.add, then,
//     when a scene exists, Actor.addDelayed + spendToWhole);
//   * Bestiary is ported: the trap under each sheep is recorded through
//     findClass(t.javaClassName()) exactly like Trap::trigger().
//
// LINK ANCHOR: the batch's static-archive rule -- a never-called volatile
// thunk kLinkSheep (read as `(void)kLinkSheep` in activate()) keeps
// Sheep.cpp.obj and its SPD_REGISTER_CLASS initializer from being dropped when
// the sheep is reached only by its dotted class name.
//
// The class registers itself by hand in FlockTrap.cpp, so the generated save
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

class FlockTrap : public Trap {
public:
	// Java's instance initializer (:42-45).
	FlockTrap();

	// Java: @Override public void activate() (:49-83)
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
