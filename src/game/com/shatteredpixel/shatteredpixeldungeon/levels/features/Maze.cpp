// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.features.Maze (SPN v4.0.3),
// implementation. Maze.h owns the scope; this file mirrors every Java loop,
// including the random draw order.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/Maze.h"

#include <cstdint>
#include <cstdlib>

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace features {

using spd::game::com::watabou::utils::BoolArray;
using spd::game::com::watabou::utils::Random;
using spd::game::com::watabou::utils::Rect;

namespace {

// Java int arithmetic wraps; C++ signed overflow is UB.
int32_t javaAdd(int32_t a, int32_t b) {
	return static_cast<int32_t>(static_cast<uint32_t>(a) +
	                            static_cast<uint32_t>(b));
}
int32_t javaMul(int32_t a, int32_t b) {
	return static_cast<int32_t>(static_cast<uint32_t>(a) *
	                            static_cast<uint32_t>(b));
}

// Java indexes boolean[][] unchecked and throws
// ArrayIndexOutOfBoundsException; never read out of bounds here.
uint8_t& cellAt(Maze::Grid& maze, int x, int y, const char* where) {
	if (x < 0 || static_cast<size_t>(x) >= maze.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: x=%d, rows=%d", where, x,
		                        static_cast<int>(maze.size()));
	}
	BoolArray& row = maze[static_cast<size_t>(x)];
	if (y < 0 || static_cast<size_t>(y) >= row.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: y=%d, cols=%d", where, y,
		                        static_cast<int>(row.size()));
	}
	return row[static_cast<size_t>(y)];
}

const uint8_t& cellAt(const Maze::Grid& maze, int x, int y,
                      const char* where) {
	if (x < 0 || static_cast<size_t>(x) >= maze.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: x=%d, rows=%d", where, x,
		                        static_cast<int>(maze.size()));
	}
	const BoolArray& row = maze[static_cast<size_t>(x)];
	if (y < 0 || static_cast<size_t>(y) >= row.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: y=%d, cols=%d", where, y,
		                        static_cast<int>(row.size()));
	}
	return row[static_cast<size_t>(y)];
}

// Java: new boolean[w][h] throws NegativeArraySizeException for w/h < 0.
Maze::Grid newGrid(int32_t w, int32_t h, const char* where) {
	if (w < 0 || h < 0) {
		spd::throwJavaException("NegativeArraySizeException",
		                        "%s: new boolean[%d][%d]", where, w, h);
	}
	return Maze::Grid(static_cast<size_t>(w),
	                  BoolArray(static_cast<size_t>(h), 0));
}

}  // namespace

// Java: public static boolean EMPTY = false; (:30)
bool Maze::EMPTY = false;
// Java: public static boolean FILLED = true; (:31)
bool Maze::FILLED = true;
// Java: public static boolean allowDiagonals = false; (:139)
bool Maze::allowDiagonals = false;

// Java: public static boolean[][] generate(Room r) (:33-53)
Maze::Grid Maze::generate(rooms::Room& r) {
	Grid maze = newGrid(r.width(), r.height(), "Maze::generate(Room)");

	for (int x = 0; x < static_cast<int>(maze.size()); x++) {
		for (int y = 0; y < static_cast<int>(maze[0].size()); y++) {
			if (x == 0 || x == static_cast<int>(maze.size()) - 1 || y == 0 ||
			    y == static_cast<int>(maze[0].size()) - 1) {
				cellAt(maze, x, y, "Maze::generate(Room)") = FILLED ? 1 : 0;
			}
		}
	}

	// set spaces where there are doors
	for (const spd::Ref<rooms::Room::Door>& d : r.connected.values()) {
		if (!d) {
			// Java dereferences the null Door.
			spd::throwJavaException(
				"NullPointerException",
				"Maze::generate(Room): connected room has no Door");
		}
		cellAt(maze, d->x - r.left, d->y - r.top, "Maze::generate(Room)") =
			EMPTY ? 1 : 0;
	}

	return generate(maze);
}

// Java: public static boolean[][] generate(Rect r) (:55-57)
Maze::Grid Maze::generate(const Rect& r) {
	return generate(javaAdd(r.width(), 1), javaAdd(r.height(), 1));
}

// Java: public static boolean[][] generate(Rect r, int[] terrain, int width,
//                                          int filledTerrainType) (:59-70)
Maze::Grid Maze::generate(const Rect& r, const std::vector<int32_t>& terrain,
                          int width, int filledTerrainType) {
	Grid maze = newGrid(r.width(), r.height(),
	                    "Maze::generate(Rect, terrain)");
	for (int x = 0; x < static_cast<int>(maze.size()); x++) {
		for (int y = 0; y < static_cast<int>(maze[0].size()); y++) {
			const int32_t index =
				javaAdd(javaAdd(x, r.left),
				        javaMul(javaAdd(y, r.top), width));
			if (index < 0 ||
			    static_cast<size_t>(index) >= terrain.size()) {
				spd::throwJavaException(
					"ArrayIndexOutOfBoundsException",
					"Maze::generate(Rect, terrain): index %d, terrain %d",
					index, static_cast<int>(terrain.size()));
			}
			if (terrain[static_cast<size_t>(index)] == filledTerrainType) {
				cellAt(maze, x, y, "Maze::generate(Rect, terrain)") = FILLED;
			}
		}
	}

	return generate(maze);
}

// Java: public static boolean[][] generate(int width, int height) (:72-74)
Maze::Grid Maze::generate(int width, int height) {
	return generate(newGrid(width, height, "Maze::generate(int, int)"));
}

// Java: public static boolean[][] generate(boolean[][] maze) (:76-108)
Maze::Grid Maze::generate(Grid maze) {
	if (maze.empty()) {
		// Java's do/while reads maze[0].length unconditionally.
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "Maze::generate: maze[0] with no rows");
	}

	int fails = 0;
	int x;
	int y;
	int moves;
	std::array<int, 2> mov{0, 0};
	while (fails < 2500) {
		// find a random wall point
		do {
			x = Random::Int(static_cast<int32_t>(maze.size()));
			y = Random::Int(static_cast<int32_t>(maze[0].size()));
		} while (!cellAt(maze, x, y, "Maze::generate"));

		// decide on how we're going to move
		const std::optional<std::array<int, 2>> direction =
			decideDirection(maze, x, y);
		if (!direction) {
			fails++;
		} else {
			fails = 0;
			moves = 0;
			mov = *direction;
			do {
				x = javaAdd(x, mov[0]);
				y = javaAdd(y, mov[1]);
				cellAt(maze, x, y, "Maze::generate") = FILLED;
				moves++;
			} while (Random::Int(moves) == 0 &&
			         checkValidMove(maze, x, y, mov));
		}
	}

	return maze;
}

// Java: private static int[] decideDirection(boolean[][] maze, int x, int y)
// (:110-137)
std::optional<std::array<int, 2>> Maze::decideDirection(Grid& maze, int x,
                                                       int y) {
	// attempts to move up
	if (Random::Int(4) == 0 &&  // 1 in 4 chance
	    checkValidMove(maze, x, y, {0, -1})) {
		return std::array<int, 2>{0, -1};
	}

	// attempts to move right
	if (Random::Int(3) == 0 &&  // 1 in 3 chance
	    checkValidMove(maze, x, y, {1, 0})) {
		return std::array<int, 2>{1, 0};
	}

	// attempts to move down
	if (Random::Int(2) == 0 &&  // 1 in 2 chance
	    checkValidMove(maze, x, y, {0, 1})) {
		return std::array<int, 2>{0, 1};
	}

	// attempts to move left
	if (checkValidMove(maze, x, y, {-1, 0})) {
		return std::array<int, 2>{-1, 0};
	}

	return std::nullopt;
}

// Java: private static boolean checkValidMove(boolean[][] maze, int x, int y,
//                                             int[] mov) (:141-166)
bool Maze::checkValidMove(const Grid& maze, int x, int y,
                          const std::array<int, 2>& mov) {
	const int sideX = 1 - std::abs(mov[0]);
	const int sideY = 1 - std::abs(mov[1]);

	x = javaAdd(x, mov[0]);
	y = javaAdd(y, mov[1]);

	if (x <= 0 || x >= static_cast<int>(maze.size()) - 1 || y <= 0 ||
	    y >= static_cast<int>(maze[0].size()) - 1) {
		return false;
	} else if (cellAt(maze, x, y, "Maze::checkValidMove") ||
	           cellAt(maze, javaAdd(x, sideX), javaAdd(y, sideY),
	                  "Maze::checkValidMove") ||
	           cellAt(maze, javaAdd(x, -sideX), javaAdd(y, -sideY),
	                  "Maze::checkValidMove")) {
		return false;
	}

	x = javaAdd(x, mov[0]);
	y = javaAdd(y, mov[1]);

	if (x <= 0 || x >= static_cast<int>(maze.size()) - 1 || y <= 0 ||
	    y >= static_cast<int>(maze[0].size()) - 1) {
		return false;
	} else if (cellAt(maze, x, y, "Maze::checkValidMove")) {
		return false;
	} else if (!allowDiagonals &&
	           (cellAt(maze, javaAdd(x, sideX), javaAdd(y, sideY),
	                   "Maze::checkValidMove") ||
	            cellAt(maze, javaAdd(x, -sideX), javaAdd(y, -sideY),
	                   "Maze::checkValidMove"))) {
		return false;
	}

	return true;
}

}  // namespace features
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
