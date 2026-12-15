// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret.SecretMazeRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   secret/SecretMazeRoom.java (126 lines)
//
// WHAT THIS IS: a big hidden maze (14..18 square). Maze.generate() carves it,
// PathFinder finds the cell farthest from the entrance, and a depth-scaled
// never-cursed weapon or armour prize (33% chance of an extra upgrade) is
// dropped there in a chest.
//
// PORTED
//   * minWidth()/minHeight()/maxWidth()/maxHeight() (14..18).
//   * paint(): the WALL ring and EMPTY floor, the PathFinder map-size calls,
//     the entrance lookup, the whole prize selection and upgrade block, and
//     the HIDDEN entrance.
//
// UNPORTED DEPENDENCIES (TODOs at their Java call sites)
//   * Maze (levels/features/Maze.h) is not ported at this commit. Java sets
//     Maze.allowDiagonals = false and generates the maze grid, which decides
//     the walls, the passable array and the farthest cell, and consumes an
//     RNG stream of its own. The maze layout and the prize placement cannot
//     be reproduced; the prize selection below keeps every draw it makes.
//
// REPRESENTATION DECISIONS
//   * Java's casts to Weapon/Armor become the documented -fno-rtti
//     isInstanceOf() check plus a static_pointer_cast; a mismatch raises
//     ClassCastException like Java's cast.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/secret/SecretRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace secret {

class SecretMazeRoom : public SecretRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
		"SecretMazeRoom";

	SecretMazeRoom() = default;
	~SecretMazeRoom() override = default;

	// Java: @Override public int minWidth() (:41-44) / minHeight() (:46-49) /
	// maxWidth() (:51-54) / maxHeight() (:56-59)
	int minWidth() const override;
	int minHeight() const override;
	int maxWidth() const override;
	int maxHeight() const override;

	// Java: @Override public void paint(Level level) (:61-125)
	void paint(Level& level) override;

	// -fno-rtti type test: true for SecretMazeRoom and its bases.
	bool isInstanceOf(const char* javaClassName) const override;

	// Registry identity.
	const char* javaClassName() const override;
};

}  // namespace secret
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
