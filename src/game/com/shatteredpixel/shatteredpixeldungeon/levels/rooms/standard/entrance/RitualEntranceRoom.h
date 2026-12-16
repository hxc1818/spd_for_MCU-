// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.
// RitualEntranceRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/entrance/RitualEntranceRoom.java
//
// WHAT THIS IS: the ritual standard room as a level entrance. It forces LARGE
// and overrides the ritual's loot seam: instead of dropping a prize or a
// potion/scroll on the pedestal, placeloot() writes ENTRANCE and records a
// REGULAR_ENTRANCE transition at that point.
//
// CONSTRUCTOR: sizeCatProbs() is overridden, so the constructor passes
// RitualRoom's DeferSizeCat tag and calls setSizeCat() once -- Java's virtual
// instance initialiser consumes exactly one draw with the override table
// (StandardRoom.h).
#pragma once

#include <array>

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/RitualRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {
namespace entrance {

class RitualEntranceRoom : public RitualRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance."
		"RitualEntranceRoom";

	RitualEntranceRoom();

	// Java: @Override public float[] sizeCatProbs() { return new float[]{0, 1, 0}; }
	std::array<float, 3> sizeCatProbs() const override;

	// Java: @Override public boolean isEntrance() { return true; }
	bool isEntrance() const override;

	// Registry identity.
	const char* javaClassName() const override;

protected:
	// Java: @Override protected void placeloot(Level level, Point p)
	void placeloot(Level& level,
	               const spd::game::com::watabou::utils::Point& p) override;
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
