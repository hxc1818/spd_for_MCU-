// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.
// RuinsEntranceRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/entrance/RuinsEntranceRoom.java
//
// WHAT THIS IS: the ruins standard room as a level entrance. It raises the
// minimum size to 7, uses the {2,1,0} size table, and picks the entrance with
// a 30-try loop: normally a non-WALL cell with no mob, after 30 tries any cell
// that has a 4-neighbour which is neither WALL nor REGION_DECO (still
// mob-free). It then clears the 8 neighbours to EMPTY and records a
// REGULAR_ENTRANCE transition.
//
// CONSTRUCTOR: sizeCatProbs() is overridden, so the constructor passes
// RuinsRoom's DeferSizeCat tag and calls setSizeCat() once -- Java's virtual
// instance initialiser consumes exactly one draw with the override table
// (StandardRoom.h).
#pragma once

#include <array>

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/RuinsRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {
namespace entrance {

class RuinsEntranceRoom : public RuinsRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance."
		"RuinsEntranceRoom";

	RuinsEntranceRoom();

	// Java: @Override public int minWidth()/minHeight()
	int minWidth() const override;
	int minHeight() const override;

	// Java: @Override public float[] sizeCatProbs() { return new float[]{2, 1, 0}; }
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
