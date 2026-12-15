// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.traps.
// SummoningTrap (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/traps/
//   SummoningTrap.java (107 lines)
//
// PORTED:
//   * the instance initializer (:40-43): color = TEAL, shape = WAVES;
//   * activate()'s mob count (:48-54);
//   * its candidate collection (:56-63): the eight NEIGHBOURS8 cells with no
//     char and (passable || avoid);
//   * the respawn-point draw (:65-72): Random.index + ArrayList.remove, which
//     is exactly Java's "pick a random candidate until nMobs is spent".
//
// GUARDED (unported dependencies; the Java lines are named in the .cpp):
//   * the spawn loop (:74-89): Level::createMob() is a loud stub (the mob
//     rotation needs MobSpawner) and GameScene::add needs the scenes layer;
//   * the post-spawn loop (:91-104): it re-triggers traps under the new mobs
//     and calls ScrollOfTeleportation.appear + Dungeon.level.occupyCell.
//     appear() and occupyCell() ARE ported now (and so are Trap's
//     disarm/reveal/activate), but Bestiary is not, and the loop iterates
//     the mobs the spawn loop could not create.
//
// A null Dungeon.level is Java's NPE at Dungeon.level.passable and is raised
// as NullPointerException.
//
// The class registers itself by hand in SummoningTrap.cpp, so the generated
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

class SummoningTrap : public Trap {
public:
	// Java's instance initializer (:40-43).
	SummoningTrap();

	// Java: @Override public void activate() (:45-106).
	void activate() override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;

private:
	// Java (:38): private static final float DELAY = 2f;
	static constexpr float DELAY = 2.0f;
};

}  // namespace traps
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
