// SPD C++17 port --
// com.shatteredpixel.shatteredpixeldungeon.tiles.WallBlockingTilemap. See the
// header.
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/WallBlockingTilemap.h"

#include <algorithm>
#include <cstring>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTileSheet.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace tiles {

using spd::game::com::watabou::noosa::Texture;
using spd::game::com::watabou::noosa::TextureFilm;

namespace {

// The two `instanceof` targets (see the header note).
const char* const kHallsBossLevelName =
    "com.shatteredpixel.shatteredpixeldungeon.levels.HallsBossLevel";
const char* const kMiningLevelName =
    "com.shatteredpixel.shatteredpixeldungeon.levels.MiningLevel";

}  // namespace

// Java: public WallBlockingTilemap() (:44-47). The texture comes from the
// caller instead of Assets (see the header).
WallBlockingTilemap::WallBlockingTilemap(const spd::Ref<Texture>& tex)
    : Tilemap(tex, TextureFilm(tex, SIZE, SIZE)) {
	SPD_ASSERT(Dungeon::level != nullptr,
	           "WallBlockingTilemap: no Dungeon.level");
	if (Dungeon::level == nullptr) return;

	// Java: map( new int[Dungeon.level.length()], Dungeon.level.width() );
	// The zero-filled array is BLOCK_RIGHT until updateMap() runs (the map()
	// call dispatches to the override, exactly like Java).
	map(std::vector<int>(static_cast<size_t>(Dungeon::level->length()), 0),
	    Dungeon::level->width());
}

// Java: @Override public synchronized void updateMap() (:50-63)
void WallBlockingTilemap::updateMap() {
	for (int cell = 0; cell < static_cast<int>(data.size()); cell++) {
		// force all top/bottom row, and none-discoverable cells to cleared
		if (!discoverableAt(cell) || (cell - mapWidth) <= 0 ||
		    (cell + mapWidth) >= size) {
			data[static_cast<size_t>(cell)] = CLEARED;
		} else {
			updateMapCell(cell);
		}
	}

	Tilemap::updateMap();
}

// Java: @Override public synchronized void updateMapCell( int cell )
// (:67-192)
void WallBlockingTilemap::updateMapCell(int cell) {
	// Java indexes data[cell] unchecked; the port skips an out-of-range cell
	// (updateMap/updateArea keep their own calls in range).
	if (Dungeon::level == nullptr || cell < 0 ||
	    static_cast<size_t>(cell) >= data.size()) {
		return;
	}

	const char* const levelName = Dungeon::level->javaClassName();
	const bool hallsBoss =
	    levelName != nullptr && std::strcmp(levelName, kHallsBossLevelName) == 0;
	const bool mining =
	    levelName != nullptr && std::strcmp(levelName, kMiningLevelName) == 0;

	// FIXME this is to address the wall blocking looking odd on the new yog
	// floor. The true solution is to improve the fog of war so the blockers
	// aren't necessary.
	if (hallsBoss) {
		data[static_cast<size_t>(cell)] = CLEARED;
		Tilemap::updateMapCell(cell);
		return;
	}

	// non-wall tiles
	if (!wall(cell)) {

		// clear empty floor tiles and cells which are visible
		if (!fogHidden(cell) || !wall(cell + mapWidth)) {
			curr = CLEARED;

			// block wall overhang if:
			// - There are cells 2x below
			// - The cell below is a wall and visible
			// - All of left, below-left, right, below-right is either a wall
			//   or hidden
		} else if (!fogHidden(cell + mapWidth) &&
		           (fogHidden(cell - 1) || wall(cell - 1)) &&
		           (fogHidden(cell + 1) || wall(cell + 1)) &&
		           (fogHidden(cell - 1 + mapWidth) ||
		            wall(cell - 1 + mapWidth)) &&
		           (fogHidden(cell + 1 + mapWidth) ||
		            wall(cell + 1 + mapWidth))) {
			curr = BLOCK_BELOW;

		} else {
			curr = BLOCK_NONE;
		}

		// wall tiles
	} else {

		// camera-facing wall tiles
		if (!wall(cell + mapWidth)) {

			// Block a camera-facing wall if:
			// - the cell above, above-left, or above-right is not a wall,
			//   visible, and has a wall below
			// - none of the remaining 5 neighbour cells are both not a wall
			//   and visible

			// if all 3 above are wall we can shortcut and just clear the cell
			// unless one or more is a shelf, or we can mine, then we have to
			// just block none
			if (wall(cell - 1 - mapWidth) && wall(cell - mapWidth) &&
			    wall(cell + 1 - mapWidth)) {
				if (shelf(cell - 1 - mapWidth) || shelf(cell - mapWidth) ||
				    shelf(cell + 1 - mapWidth) || mining) {
					curr = BLOCK_NONE;
				} else {
					curr = CLEARED;
				}

			} else if ((!wall(cell - 1 - mapWidth) &&
			            !fogHidden(cell - 1 - mapWidth) &&
			            wall(cell - 1)) ||
			           (!wall(cell - mapWidth) &&
			            !fogHidden(cell - mapWidth)) ||
			           (!wall(cell + 1 - mapWidth) &&
			            !fogHidden(cell + 1 - mapWidth) &&
			            wall(cell + 1))) {

				if (!fogHidden(cell + mapWidth) ||
				    (!wall(cell - 1) && !fogHidden(cell - 1)) ||
				    (!wall(cell - 1 + mapWidth) &&
				     !fogHidden(cell - 1 + mapWidth)) ||
				    (!wall(cell + 1) && !fogHidden(cell + 1)) ||
				    (!wall(cell + 1 + mapWidth) &&
				     !fogHidden(cell + 1 + mapWidth))) {
					curr = CLEARED;
				} else {
					curr = BLOCK_ALL;
				}

			} else {
				curr = BLOCK_NONE;
			}

			// internal wall tiles
		} else {

			// Block the side of an internal wall if:
			// - any cells above, the one directly below, or the cell itself is
			//   visible
			// and all of the following are NOT true:
			// - the cell has no neighbours on that side
			// - the top-side neighbour is visible and the side neighbour isn't
			//   a wall.
			// - the side neighbour is both not a wall and visible
			// - the bottom-side neighbour is both not a wall and visible

			curr = BLOCK_NONE;

			if (!fogHidden(cell - mapWidth) ||
			    !fogHidden(cell - mapWidth - 1) ||
			    !fogHidden(cell - mapWidth + 1) || !fogHidden(cell) ||
			    !fogHidden(cell + mapWidth)) {

				// right side
				if (((cell + 1) % mapWidth == 0) ||
				    (!wall(cell + 1) && !fogHidden(cell + 1 - mapWidth)) ||
				    (!wall(cell + 1) && !fogHidden(cell + 1)) ||
				    (!wall(cell + 1 + mapWidth) &&
				     !fogHidden(cell + 1 + mapWidth))) {
					// do nothing
				} else {
					curr += 1;
				}

				// left side
				if ((cell % mapWidth == 0) ||
				    (!wall(cell - 1) && !fogHidden(cell - 1 - mapWidth)) ||
				    (!wall(cell - 1) && !fogHidden(cell - 1)) ||
				    (!wall(cell - 1 + mapWidth) &&
				     !fogHidden(cell - 1 + mapWidth))) {
					// do nothing
				} else {
					curr += 2;
				}

				if (curr == BLOCK_NONE) {
					curr = CLEARED;
				}
			}
		}
	}

	if (data[static_cast<size_t>(cell)] != curr) {
		data[static_cast<size_t>(cell)] = curr;
		Tilemap::updateMapCell(cell);
	}
}

// Java: private boolean fogHidden( int cell ) (:194-202)
bool WallBlockingTilemap::fogHidden(int cell) {
	if (!visitedAt(cell) && !mappedAt(cell)) {
		return true;
	} else if (wall(cell) && cell + mapWidth < size && !wall(cell + mapWidth) &&
	           !visitedAt(cell + mapWidth) && !mappedAt(cell + mapWidth)) {
		return true;
	}
	return false;
}

// Java: private boolean wall( int cell ) (:204-206)
bool WallBlockingTilemap::wall(int cell) {
	return DungeonTileSheet::wallStitcheable(mapAt(cell));
}

// Java: private boolean shelf( int cell ) (:208-210)
bool WallBlockingTilemap::shelf(int cell) {
	return mapAt(cell) == levels::Terrain::BOOKSHELF;
}

// Java: private boolean door( int cell ) (:212-214)
bool WallBlockingTilemap::door(int cell) {
	return DungeonTileSheet::doorTile(mapAt(cell));
}

// Java: public synchronized void updateArea( int cell, int radius ) (:216-227)
void WallBlockingTilemap::updateArea(int cell, int radius) {
	// Java divides by mapWidth unguarded (ArithmeticException on 0).
	SPD_ASSERT(mapWidth > 0, "WallBlockingTilemap::updateArea: no map");
	if (mapWidth <= 0) return;

	const int l = cell % mapWidth - radius;
	const int t = cell / mapWidth - radius;
	const int r = cell % mapWidth - radius + 1 + 2 * radius;
	const int b = cell / mapWidth - radius + 1 + 2 * radius;
	updateArea(std::max(0, l), std::max(0, t), std::min(mapWidth - 1, r - l),
	           std::min(mapHeight - 1, b - t));
}

// Java: public synchronized void updateArea( int x, int y, int w, int h )
// (:229-238)
void WallBlockingTilemap::updateArea(int areaX, int areaY, int areaW,
                                     int areaH) {
	// Java:
	//   for (int i = x; i <= x+w; i++)
	//     for (int j = y; j <= y+h; j++)
	//       cell = i + j*mapWidth;
	//       if (cell < data.length && data[cell] != CLEARED) updateMapCell(cell);
	// The inclusive bounds are Java's (the area is (w+1) x (h+1)). A negative
	// cell is undefined behaviour in C++ instead of Java's AIOOBE, so the port
	// skips it (the cell/radius overload clamps its rectangle non-negative).
	for (int i = areaX; i <= areaX + areaW; i++) {
		for (int j = areaY; j <= areaY + areaH; j++) {
			const int cell = i + j * mapWidth;
			if (cell >= 0 && cell < static_cast<int>(data.size()) &&
			    data[static_cast<size_t>(cell)] != CLEARED) {
				updateMapCell(cell);
			}
		}
	}
}

// Port-only accessor, see the header.
int WallBlockingTilemap::visualAt(int pos) const {
	if (pos < 0 || static_cast<size_t>(pos) >= data.size()) return -1;
	return data[static_cast<size_t>(pos)];
}

// Java indexes map[cell] unchecked. Bounds-checked here (see the header).
int WallBlockingTilemap::mapAt(int cell) const {
	if (Dungeon::level == nullptr || cell < 0 ||
	    static_cast<size_t>(cell) >= Dungeon::level->map.size()) {
		return -1;
	}
	return Dungeon::level->map[static_cast<size_t>(cell)];
}

// Java: Dungeon.level.discoverable[cell] -- allocated lazily by cleanWalls(),
// so an empty array is Java's null. FogOfWar's policy: false.
bool WallBlockingTilemap::discoverableAt(int cell) const {
	if (Dungeon::level == nullptr || cell < 0) return false;
	const auto& cells = Dungeon::level->discoverable;
	const size_t idx = static_cast<size_t>(cell);
	return idx < cells.size() && cells[idx] != 0;
}

// Java: Dungeon.level.visited[cell] -- same bounds policy as discoverableAt().
bool WallBlockingTilemap::visitedAt(int cell) const {
	if (Dungeon::level == nullptr || cell < 0) return false;
	const auto& cells = Dungeon::level->visited;
	const size_t idx = static_cast<size_t>(cell);
	return idx < cells.size() && cells[idx] != 0;
}

// Java: Dungeon.level.mapped[cell] -- same bounds policy as discoverableAt().
bool WallBlockingTilemap::mappedAt(int cell) const {
	if (Dungeon::level == nullptr || cell < 0) return false;
	const auto& cells = Dungeon::level->mapped;
	const size_t idx = static_cast<size_t>(cell);
	return idx < cells.size() && cells[idx] != 0;
}

}  // namespace tiles
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
