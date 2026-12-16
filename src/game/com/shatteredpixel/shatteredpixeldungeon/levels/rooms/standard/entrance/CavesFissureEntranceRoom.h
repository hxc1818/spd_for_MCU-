// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.
// CavesFissureEntranceRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/entrance/CavesFissureEntranceRoom.java
//
// WHAT THIS IS: the caves-fissure standard room as a level entrance. It uses
// the {3,1,0} size table and, after the fissure is drawn, samples random inner
// points until one is neither CHASM nor EMPTY_SP and has no mob, turns any
// CHASM 4-neighbour into EMPTY, writes ENTRANCE and records a
// REGULAR_ENTRANCE transition.
//
// CONSTRUCTOR: sizeCatProbs() is overridden, so the constructor passes
// CavesFissureRoom's DeferSizeCat tag and calls setSizeCat() once -- Java's
// virtual instance initialiser consumes exactly one draw with the override
// table (StandardRoom.h).
#pragma once

#include <array>

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/CavesFissureRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {
namespace entrance {

class CavesFissureEntranceRoom : public CavesFissureRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance."
		"CavesFissureEntranceRoom";

	CavesFissureEntranceRoom();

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
