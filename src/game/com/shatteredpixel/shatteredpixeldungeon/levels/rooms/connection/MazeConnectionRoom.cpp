// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.connection.
// MazeConnectionRoom (SPN v4.0.3). See MazeConnectionRoom.h, including the
// local Maze helper note.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/connection/MazeConnectionRoom.h"

#include <array>
#include <cstdint>
#include <optional>
#include <vector>

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace connection {

using spd::game::com::watabou::utils::Random;

using painters::Painter;

namespace {

// ---------------------------------------------------------------------------
// Maze helper -- a faithful local port of levels/features/Maze.java (which is
// not yet ported; see the header).
//
// Java's `boolean[][]` is indexed [x][y] (width first), exactly as
// Maze.generate(Room) builds it. EMPTY is false, FILLED is true; uint8_t keeps
// each cell a real object.
// ---------------------------------------------------------------------------

using MazeArray = std::vector<std::vector<uint8_t>>;

constexpr uint8_t MAZE_EMPTY = 0;
constexpr uint8_t MAZE_FILLED = 1;

// Java's `Maze.allowDiagonals`: MazeConnectionRoom sets it false before
// generating, and that is the only value this file uses.
constexpr bool MAZE_ALLOW_DIAGONALS = false;

// Java indexes its arrays unchecked; C++ vector[] would be UB.
uint8_t mazeRead(const MazeArray& maze, int x, int y) {
	if (x < 0 || y < 0 || static_cast<size_t>(x) >= maze.size() ||
	    static_cast<size_t>(y) >= maze[static_cast<size_t>(x)].size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "MazeConnectionRoom: maze index %d,%d", x, y);
	}
	return maze[static_cast<size_t>(x)][static_cast<size_t>(y)];
}

uint8_t& mazeAt(MazeArray& maze, int x, int y) {
	if (x < 0 || y < 0 || static_cast<size_t>(x) >= maze.size() ||
	    static_cast<size_t>(y) >= maze[static_cast<size_t>(x)].size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "MazeConnectionRoom: maze index %d,%d", x, y);
	}
	return maze[static_cast<size_t>(x)][static_cast<size_t>(y)];
}

// Java: private static boolean checkValidMove(boolean[][] maze, int x, int y,
//                                            int[] mov) (Maze.java:141-166)
bool checkValidMove(const MazeArray& maze, int x, int y,
                    const std::array<int, 2>& mov) {
	const int sideX = 1 - spd::Math::abs(mov[0]);
	const int sideY = 1 - spd::Math::abs(mov[1]);

	x += mov[0];
	y += mov[1];

	if (x <= 0 || x >= static_cast<int>(maze.size()) - 1 || y <= 0 ||
	    y >= static_cast<int>(maze[0].size()) - 1) {
		return false;
	} else if (mazeRead(maze, x, y) != MAZE_EMPTY ||
	           mazeRead(maze, x + sideX, y + sideY) != MAZE_EMPTY ||
	           mazeRead(maze, x - sideX, y - sideY) != MAZE_EMPTY) {
		return false;
	}

	x += mov[0];
	y += mov[1];

	if (x <= 0 || x >= static_cast<int>(maze.size()) - 1 || y <= 0 ||
	    y >= static_cast<int>(maze[0].size()) - 1) {
		return false;
	} else if (mazeRead(maze, x, y) != MAZE_EMPTY) {
		return false;
	} else if (!MAZE_ALLOW_DIAGONALS &&
	           (mazeRead(maze, x + sideX, y + sideY) != MAZE_EMPTY ||
	            mazeRead(maze, x - sideX, y - sideY) != MAZE_EMPTY)) {
		return false;
	}

	return true;
}

// Java: private static int[] decideDirection(boolean[][] maze, int x, int y)
// (Maze.java:110-137). null is std::nullopt.
//
// The && short-circuit is load-bearing: each attempt draws its Random.Int only
// when the previous ones failed, exactly as Java.
std::optional<std::array<int, 2>> decideDirection(const MazeArray& maze, int x,
                                                  int y) {
	// attempts to move up
	if (Random::Int(4) == 0 && checkValidMove(maze, x, y, {0, -1})) {  // 1 in 4
		return std::array<int, 2>{0, -1};
	}

	// attempts to move right
	if (Random::Int(3) == 0 && checkValidMove(maze, x, y, {1, 0})) {  // 1 in 3
		return std::array<int, 2>{1, 0};
	}

	// attempts to move down
	if (Random::Int(2) == 0 && checkValidMove(maze, x, y, {0, 1})) {  // 1 in 2
		return std::array<int, 2>{0, 1};
	}

	// attempts to move left
	if (checkValidMove(maze, x, y, {-1, 0})) {
		return std::array<int, 2>{-1, 0};
	}

	return std::nullopt;
}

// Java: public static boolean[][] generate(boolean[][] maze) (Maze.java:76-108)
MazeArray generateMaze(MazeArray maze) {
	if (maze.empty() || maze[0].empty()) {
		spd::throwJavaException(
			"NegativeArraySizeException",
			"MazeConnectionRoom: maze of %d x %d",
			static_cast<int>(maze.size()),
			maze.empty() ? 0 : static_cast<int>(maze[0].size()));
	}

	int fails = 0;
	while (fails < 2500) {
		int x;
		int y;

		// find a random wall point
		do {
			x = Random::Int(static_cast<int32_t>(maze.size()));
			y = Random::Int(static_cast<int32_t>(maze[0].size()));
		} while (mazeRead(maze, x, y) == MAZE_EMPTY);

		// decide on how we're going to move
		const std::optional<std::array<int, 2>> mov =
			decideDirection(maze, x, y);
		if (!mov.has_value()) {
			fails++;
		} else {
			fails = 0;
			int moves = 0;
			do {
				x += (*mov)[0];
				y += (*mov)[1];
				mazeAt(maze, x, y) = MAZE_FILLED;
				moves++;
			} while (Random::Int(moves) == 0 &&
			         checkValidMove(maze, x, y, *mov));
		}
	}

	return maze;
}

// Java: public static boolean[][] generate(Room r) (Maze.java:33-53)
MazeArray generateMaze(Room& r) {
	const int w = r.width();
	const int h = r.height();
	if (w <= 0 || h <= 0) {
		spd::throwJavaException("NegativeArraySizeException",
		                        "MazeConnectionRoom: room of %d x %d", w, h);
	}

	MazeArray maze(static_cast<size_t>(w),
	               std::vector<uint8_t>(static_cast<size_t>(h), MAZE_EMPTY));

	for (int x = 0; x < w; x++) {
		for (int y = 0; y < h; y++) {
			if (x == 0 || x == w - 1 || y == 0 || y == h - 1) {
				maze[static_cast<size_t>(x)][static_cast<size_t>(y)] =
					MAZE_FILLED;
			}
		}
	}

	// set spaces where there are doors
	for (const spd::Ref<Room::Door>& door : r.connected.values()) {
		if (door == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"MazeConnectionRoom: connected room has no Door yet");
		}
		mazeAt(maze, door->x - r.left, door->y - r.top) = MAZE_EMPTY;
	}

	return generateMaze(std::move(maze));
}

}  // namespace

MazeConnectionRoom::MazeConnectionRoom() = default;

// Java: @Override public void paint(Level level) (:31-59)
void MazeConnectionRoom::paint(Level& level) {
	Painter::fill(level, *this, 1, Terrain::EMPTY);

	// true = space, false = wall
	MazeArray maze = generateMaze(*this);

	// if we're a small maze, ensure we generated a pattern with a filled center
	// this increases the likelihood of things looking mazey
	while (width() >= 5 && height() >= 5 && (width() <= 7 || height() <= 7) &&
	       mazeRead(maze, width() / 2, height() / 2) == MAZE_EMPTY) {
		maze = generateMaze(*this);
	}

	Painter::fill(level, *this, 1, Terrain::EMPTY);
	for (int x = 0; x < static_cast<int>(maze.size()); x++) {
		for (int y = 0; y < static_cast<int>(maze[0].size()); y++) {
			if (mazeRead(maze, x, y) == MAZE_FILLED) {
				Painter::fill(level, x + left, y + top, 1, 1, Terrain::WALL);
			}
		}
	}

	for (const spd::Ref<Door>& door : connected.values()) {
		if (door == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"MazeConnectionRoom::paint(): connected room has no Door yet");
		}
		door->set(Door::Type::HIDDEN);
	}
}

// Java: @Override public int maxConnections(int direction) { return 2; }
// (:61-64)
int MazeConnectionRoom::maxConnections(int direction) const {
	(void)direction;
	return 2;
}

const char* MazeConnectionRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

namespace {

const bool kRegisteredMazeConnectionRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.connection."
	"MazeConnectionRoom",
	MazeConnectionRoom);

}  // namespace

}  // namespace connection
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
