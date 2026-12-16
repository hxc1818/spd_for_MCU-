// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.
// RingEntranceRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/entrance/RingEntranceRoom.java
//
// WHAT THIS IS: the ring standard room as a level entrance. It forces LARGE,
// fills the centre with special floor and turns RingRoom's centre-detail seam
// into the entrance: placeCenterDetail() writes ENTRANCE_SP and records a
// REGULAR_ENTRANCE transition at that cell (instead of dropping a prize).
//
// CONSTRUCTOR: sizeCatProbs() is overridden, so the constructor passes
// RingRoom's DeferSizeCat tag and calls setSizeCat() once -- Java's virtual
// instance initialiser consumes exactly one draw with the override table
// (StandardRoom.h).
#pragma once

#include <array>

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/RingRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {
namespace entrance {

class RingEntranceRoom : public RingRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance."
		"RingEntranceRoom";

	RingEntranceRoom();

	// Java: @Override public float[] sizeCatProbs() { return new float[]{0, 1, 0}; }
	std::array<float, 3> sizeCatProbs() const override;

	// Java: @Override public boolean isEntrance() { return true; }
	bool isEntrance() const override;

	// Registry identity.
	const char* javaClassName() const override;

protected:
	// Java: @Override protected int centerDecoTiles() { return Terrain.EMPTY_SP; }
	int centerDecoTiles() override;

	// Java: @Override protected void placeCenterDetail(Level level, int pos)
	void placeCenterDetail(Level& level, int pos) override;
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
