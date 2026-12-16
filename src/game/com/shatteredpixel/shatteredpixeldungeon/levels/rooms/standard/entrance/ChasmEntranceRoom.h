// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.
// ChasmEntranceRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/entrance/ChasmEntranceRoom.java
//
// WHAT THIS IS: the chasm standard room as a level entrance. It raises the
// minimum size to 7, uses the {2,1,0} size table, and picks the entrance with
// a 30-try loop: normally a non-CHASM cell with no mob, after 30 tries any
// cell that has a non-CHASM 4-neighbour (still mob-free). It then clears the 8
// neighbours to EMPTY and records a REGULAR_ENTRANCE transition.
//
// CONSTRUCTOR: sizeCatProbs() is overridden, so the constructor passes
// ChasmRoom's DeferSizeCat tag and calls setSizeCat() once -- Java's virtual
// instance initialiser consumes exactly one draw with the override table
// (StandardRoom.h).
#pragma once

#include <array>

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/ChasmRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {
namespace entrance {

class ChasmEntranceRoom : public ChasmRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance."
		"ChasmEntranceRoom";

	ChasmEntranceRoom();

	// Java: @Override public int minHeight()/minWidth()
	int minHeight() const override;
	int minWidth() const override;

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
