// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.
// LibraryRingEntranceRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/entrance/LibraryRingEntranceRoom.java
//
// WHAT THIS IS: the library-ring standard room as a level entrance. It raises
// the minimum size to 13, forces LARGE, and after the ring is drawn fills the
// interior with EMPTY_SP, puts ENTRANCE_SP and a REGULAR_ENTRANCE transition at
// the centre, registers a Carpet custom tile, then carves a random straight
// line of EMPTY_SP from the centre until it reaches an EMPTY cell (direction
// chosen with Java's exact draw order).
//
// CONSTRUCTOR: sizeCatProbs() is overridden, so the constructor passes
// LibraryRingRoom's DeferSizeCat tag and calls setSizeCat() once -- Java's
// virtual instance initialiser consumes exactly one draw with the override
// table (StandardRoom.h).
#pragma once

#include <array>

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/LibraryRingRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {
namespace entrance {

class LibraryRingEntranceRoom : public LibraryRingRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance."
		"LibraryRingEntranceRoom";

	LibraryRingEntranceRoom();

	// Java: @Override public int minWidth()/minHeight()
	int minWidth() const override;
	int minHeight() const override;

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
