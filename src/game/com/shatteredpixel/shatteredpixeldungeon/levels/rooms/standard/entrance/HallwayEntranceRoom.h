// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.
// HallwayEntranceRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/entrance/HallwayEntranceRoom.java
//
// WHAT THIS IS: the hallway standard room as a level entrance. HallwayRoom
// already writes ENTRANCE_SP at the centre when isEntrance() is true; this
// subclass only overrides isEntrance() and, after the base paint, finds that
// ENTRANCE_SP cell among the room's points and records a REGULAR_ENTRANCE
// LevelTransition for it. No sizeCatProbs() override exists in Java, so the
// inherited size table (and its single constructor draw) is unchanged.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/HallwayRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {
namespace entrance {

class HallwayEntranceRoom : public HallwayRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance."
		"HallwayEntranceRoom";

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
