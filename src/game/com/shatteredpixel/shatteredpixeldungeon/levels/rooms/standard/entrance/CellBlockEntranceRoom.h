// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.
// CellBlockEntranceRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/entrance/CellBlockEntranceRoom.java
//
// WHAT THIS IS: the cell-block standard room as a level entrance. It forces
// LARGE and, after the cells are drawn, samples random inner points with
// Room.random(3) until one is EMPTY_SP and has no DOOR in its 8 neighbours;
// that cell becomes ENTRANCE_SP and gets a REGULAR_ENTRANCE transition.
//
// CONSTRUCTOR: sizeCatProbs() is overridden, so the constructor passes
// CellBlockRoom's DeferSizeCat tag and calls setSizeCat() once -- Java's
// virtual instance initialiser consumes exactly one draw with the override
// table (StandardRoom.h).
#pragma once

#include <array>

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/CellBlockRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {
namespace entrance {

class CellBlockEntranceRoom : public CellBlockRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance."
		"CellBlockEntranceRoom";

	CellBlockEntranceRoom();

	// Java: @Override public float[] sizeCatProbs() { return new float[]{0, 1, 0}; }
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
