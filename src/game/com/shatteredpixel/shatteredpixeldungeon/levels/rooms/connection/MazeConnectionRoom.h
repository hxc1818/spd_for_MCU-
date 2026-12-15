// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.connection.
// MazeConnectionRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   connection/MazeConnectionRoom.java (65 lines)
//
// WHAT THIS IS: a connection room painted as a maze -- Painter.fill the
// interior, grow a maze over the room rect with Maze.generate, retry while a
// small maze has an empty centre, stamp the FILLED cells as WALL, then mark
// every door HIDDEN. maxConnections() is 2 in every direction.
//
// MAZE FEATURE: levels/features/Maze is NOT ported at this commit and is not in
// this worker's file set. Its algorithm (Maze.java: generate(Room),
// generate(boolean[][]), decideDirection, checkValidMove) is reproduced
// faithfully as documented helpers inside MazeConnectionRoom.cpp, with
// Maze.allowDiagonals fixed at false -- the value MazeConnectionRoom sets
// before generating. If Maze is ported later, these helpers should be replaced.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/connection/ConnectionRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace connection {

class MazeConnectionRoom : public ConnectionRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.connection."
		"MazeConnectionRoom";

	MazeConnectionRoom();

	// Java: @Override public void paint(Level level) (:31-59)
	void paint(Level& level) override;

	// Java: @Override public int maxConnections(int direction) (:61-64)
	int maxConnections(int direction) const override;

	// Registry identity.
	const char* javaClassName() const override;
};

}  // namespace connection
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
