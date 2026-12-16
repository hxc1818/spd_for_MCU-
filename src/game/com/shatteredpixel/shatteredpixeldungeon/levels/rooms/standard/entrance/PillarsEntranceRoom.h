// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.
// PillarsEntranceRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/entrance/PillarsEntranceRoom.java
//
// WHAT THIS IS: the pillars standard room as a level entrance. It uses the
// {3,1,0} size table and samples random inner points until one is not WALL,
// has no mob, and has no WALL in its 4 neighbours (skipping the northern
// neighbour, `-level.width()`, exactly like Java). That cell becomes ENTRANCE
// and gets a REGULAR_ENTRANCE transition.
//
// CONSTRUCTOR: sizeCatProbs() is overridden, so the constructor passes
// PillarsRoom's DeferSizeCat tag and calls setSizeCat() once -- Java's virtual
// instance initialiser consumes exactly one draw with the override table
// (StandardRoom.h).
#pragma once

#include <array>

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/PillarsRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {
namespace entrance {

class PillarsEntranceRoom : public PillarsRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance."
		"PillarsEntranceRoom";

	PillarsEntranceRoom();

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
