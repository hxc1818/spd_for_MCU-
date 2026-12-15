// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.DeadEndLevel (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/
//   DeadEndLevel.java (123 lines)
//
// WHAT THIS IS: the tiny fallback floor used when Dungeon.newLevel() has no
// class for a depth/branch combination. It is a 7x7 walled box with a 3x3
// empty interior, a water ring and a single entrance transition (regular on
// the main branch, a branch entrance when Dungeon.branch != 0).
//
// WHAT IS PORTED
//   * the constructor colors (:41-44);
//   * build() (:56-91): setSize(7, 7), the 3x3 floor, the water ring, the
//     branch-dependent entrance transition and the ENTRANCE tile;
//   * createMob() (:93-96, null), createMobs() (:98-101, empty) and
//     addRespawner() (:102-104, null);
//   * createItems() (:106-116): Java's Random.pushGenerator(Random.Long())
//     bracket is replayed; the Bones payload is guarded (Bones unported);
//   * randomRespawnCell() (:118-121): entrance() - width().
//
// GUARDED / UNPORTED DEPENDENCIES (named at the site in the .cpp)
//   * tilesTex()/waterTex() (:46-54): Assets is unported -> nullptr.
//   * Bones in createItems(): the remains payload cannot be read.
//
// SHADOWING, NOT OVERRIDING: Level declares createMob() and addRespawner()
// non-virtual; Java @Overrides them. Calls through a Level& keep Level's body;
// calls on a DeadEndLevel reach these.
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {

class DeadEndLevel : public Level {
public:
	// Java: the instance initializer (:41-44).
	DeadEndLevel();
	~DeadEndLevel() override = default;

	// The dotted Java name (the save registry key).
	const char* javaClassName() const override;

	// Java: @Override protected boolean build() (:56-91)
	bool build() override;

	// Java: @Override public Mob createMob() (:93-96) -- null.
	// C++ SHADOW of Level's non-virtual method.
	spd::Ref<actors::mobs::Mob> createMob();

	// Java: @Override protected void createMobs() (:98-101) -- empty.
	void createMobs() override;

	// Java: public Actor addRespawner() (:102-104) -- null.
	// C++ SHADOW of Level's non-virtual method.
	spd::Ref<actors::Actor> addRespawner();

	// Java: @Override protected void createItems() (:106-116)
	void createItems() override;

	// Java: @Override public int randomRespawnCell(Char ch) (:118-121)
	int randomRespawnCell(actors::Char* ch) override;

	// Java: @Override public String tilesTex() (:46-49) /
	// public String waterTex() (:51-54). GUARDED (Assets unported).
	const char* tilesTex() const override;
	const char* waterTex() const override;
};

}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
