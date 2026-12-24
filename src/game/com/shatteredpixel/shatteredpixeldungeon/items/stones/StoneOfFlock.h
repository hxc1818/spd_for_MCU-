// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.stones.
// StoneOfFlock (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/stones/
//   StoneOfFlock.java (74 lines)
//
// WHAT THIS IS: the runestone that fills every open cell within two path steps
// of the thrown cell with short-lived sheep.
//
// PORTED: activate() (:45-72) --
//   PathFinder.buildDistanceMap(cell, BArray.not(Dungeon.level.solid, null), 2);
//   collect reachable cells; for each inside the map, free and not a pit:
//       Sheep sheep = new Sheep(); sheep.initialize(8); sheep.pos = i;
//       GameScene.add(sheep); Dungeon.level.occupyCell(sheep);
// PathFinder/BArray, Sheep and Level::occupyCell are all ported. GameScene's
// add(Mob) body is reproduced exactly as FlockTrap.cpp does (level.mobs.add,
// then Actor::addDelayed + spendToWhole only when a scene exists).
//
// NOT PORTED: the instance initializer's image (:41-43), the CellEmitter wool
// bursts (:64, :68) and Sample audio (:69-70) -- unported asset id / pure VFX /
// audio.
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/stones/Runestone.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace stones {

class StoneOfFlock : public Runestone {
public:
	StoneOfFlock();
	~StoneOfFlock() override = default;

	// Java (:45-72).
	void activate(int32_t cell) override;

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace stones
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
