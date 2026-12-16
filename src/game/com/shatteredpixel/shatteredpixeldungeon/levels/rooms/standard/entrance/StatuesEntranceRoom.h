// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.
// StatuesEntranceRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/entrance/StatuesEntranceRoom.java
//
// WHAT THIS IS: the statues standard room as a level entrance. For rooms at
// least 11 wide or tall it centres the entrance, lays a 3x3 carpet rectangle
// (grown toward the true centre when a side is even) turned into EMPTY_DECO
// except where a STATUE already stands, and registers a Carpet custom tile;
// smaller rooms already got an ENTRANCE from StatuesRoom::paint, so it is only
// searched for and re-marked. Either way a REGULAR_ENTRANCE transition is
// recorded.
//
// CONSTRUCTOR: sizeCatProbs() is overridden, so the constructor passes
// StatuesRoom's DeferSizeCat tag and calls setSizeCat() once -- Java's virtual
// instance initialiser consumes exactly one draw with the override table
// (StandardRoom.h).
#pragma once

#include <array>

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/StatuesRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {
namespace entrance {

class StatuesEntranceRoom : public StatuesRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance."
		"StatuesEntranceRoom";

	StatuesEntranceRoom();

	// Java: @Override public float[] sizeCatProbs() { return new float[]{3, 1, 0}; }
	std::array<float, 3> sizeCatProbs() const override;

	// Java: @Override public boolean isEntrance() { return true; }
	bool isEntrance() const override;

	// Java: @Override public void paint(Level level)
	void paint(Level& level) override;

	// Registry identity.
	const char* javaClassName() const override;
};

}  // namespace entrance
}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
