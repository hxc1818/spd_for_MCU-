// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.features.Maze (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/
//   features/Maze.java (164 lines)
//
// WHAT THIS IS: the maze generator used by level painting. It takes a grid of
// FILLED/EMPTY cells (or a Room / Rect / level map slice), then carves a maze
// by repeatedly picking a random wall cell, choosing a direction, and walking
// until the walk would touch itself. The random draw order is part of level
// generation, so every loop below is copied one-to-one from Java.
//
// PORT NOTES
//   * Java boolean[][] becomes Grid = std::vector<BoolArray> (one BoolArray
//     per first index), the port-wide boolean[] spelling. Java indexes
//     maze[x][y], so the FIRST index is the row count used by
//     Random.Int(maze.length) and the second is maze[0].length. Keep that
//     order: it is not row-major in the usual sense.
//   * Java's unchecked array reads throw ArrayIndexOutOfBoundsException; the
//     port checks the index and throws the same Java exception type instead
//     of reading out of bounds.
//   * EMPTY/FILLED/allowDiagonals are non-final public statics in Java and
//     stay mutable statics here.
//   * The Java class has no state and is not Bundlable, so nothing registers.
#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <vector>

#include "game/com/watabou/utils/BArray.h"
#include "game/com/watabou/utils/Rect.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {

namespace rooms {
class Room;
}  // namespace rooms

namespace features {

class Maze {
public:
	// Java: public static boolean EMPTY = false;
	//       public static boolean FILLED = true;
	static bool EMPTY;
	static bool FILLED;

	// Java: public static boolean allowDiagonals = false;
	static bool allowDiagonals;

	// Java's boolean[][] grid: the first index is the row, the second is the
	// column inside that row.
	using Grid = std::vector<spd::game::com::watabou::utils::BoolArray>;

	// Java: public static boolean[][] generate(Room r) (:33-53)
	static Grid generate(rooms::Room& r);

	// Java: public static boolean[][] generate(Rect r) (:55-57)
	static Grid generate(const spd::game::com::watabou::utils::Rect& r);

	// Java: public static boolean[][] generate(Rect r, int[] terrain, int width,
	//                                          int filledTerrainType) (:59-70)
	static Grid generate(const spd::game::com::watabou::utils::Rect& r,
	                     const std::vector<int32_t>& terrain, int width,
	                     int filledTerrainType);

	// Java: public static boolean[][] generate(int width, int height) (:72-74)
	static Grid generate(int width, int height);

	// Java: public static boolean[][] generate(boolean[][] maze) (:76-108)
	// Takes the grid by value and returns the carved one, like Java mutating
	// and returning the same array.
	static Grid generate(Grid maze);

private:
	// Java: private static int[] decideDirection(boolean[][] maze, int x,
	//                                            int y) (:110-137).
	// std::nullopt is Java's null.
	static std::optional<std::array<int, 2>> decideDirection(Grid& maze, int x,
	                                                        int y);

	// Java: private static boolean checkValidMove(boolean[][] maze, int x,
	//                                             int y, int[] mov)
	// (:141-166)
	static bool checkValidMove(const Grid& maze, int x, int y,
	                           const std::array<int, 2>& mov);
};

}  // namespace features
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
