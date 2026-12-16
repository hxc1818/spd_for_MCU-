// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.
// StatueLineEntranceRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/entrance/StatueLineEntranceRoom.java
//
// WHAT THIS IS: the statue-line standard room as a level entrance. It raises
// the minimum size to 7 and, after the statue line is drawn, picks a random
// inner point with Room.random(3) (retrying while a mob stands there), writes
// ENTRANCE and records a REGULAR_ENTRANCE transition. It is also the Java
// superclass of RegionDecoLineEntranceRoom, which only swaps decoTerrain().
// No sizeCatProbs() override exists in Java, so the inherited size table (and
// its single constructor draw) is unchanged.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/StatueLineRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {
namespace entrance {

class StatueLineEntranceRoom : public StatueLineRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance."
		"StatueLineEntranceRoom";

	// Java: @Override public int minWidth()/minHeight()
	int minWidth() const override;
	int minHeight() const override;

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
