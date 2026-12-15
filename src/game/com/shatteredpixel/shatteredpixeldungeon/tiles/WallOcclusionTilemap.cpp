// SPD C++17 port --
// com.shatteredpixel.shatteredpixeldungeon.tiles.WallOcclusionTilemap. See the
// header.
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/WallOcclusionTilemap.h"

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

using levels::Terrain;
using spd::game::com::watabou::noosa::Texture;

// Java: public WallOcclusionTilemap() (:49-52). The texture comes from the
// caller instead of Assets (see the header).
WallOcclusionTilemap::WallOcclusionTilemap(const spd::Ref<Texture>& tex)
    : DungeonTilemap(tex) {
	// Java: map( Dungeon.level.map, Dungeon.level.width() );
	SPD_ASSERT(Dungeon::level != nullptr,
	           "WallOcclusionTilemap: no Dungeon.level");
	if (Dungeon::level == nullptr) return;

	const std::vector<int> cells(Dungeon::level->map.begin(),
	                            Dungeon::level->map.end());
	map(cells, Dungeon::level->width());
}

// Java indexes map[] unchecked. map_ is a std::vector, so an out-of-range read
// is undefined behaviour; after an assertion it reads as -1 ("nothing there").
int WallOcclusionTilemap::mapAt(int pos) const {
	SPD_ASSERT(pos >= 0 && static_cast<size_t>(pos) < map_.size(),
	           "WallOcclusionTilemap: map index out of range");
	if (pos < 0 || static_cast<size_t>(pos) >= map_.size()) return -1;
	return map_[static_cast<size_t>(pos)];
}

// Java: Dungeon.level.discoverable[pos] -- the array is allocated lazily by
// cleanWalls(), so an empty array is Java's null. FogOfWar's policy: false.
bool WallOcclusionTilemap::discoverableAt(int pos) const {
	if (Dungeon::level == nullptr || pos < 0) return false;
	const auto& cells = Dungeon::level->discoverable;
	const size_t idx = static_cast<size_t>(pos);
	return idx < cells.size() && cells[idx] != 0;
}

// Java: Dungeon.level.pit[pos] -- same bounds policy as discoverableAt().
bool WallOcclusionTilemap::pitAt(int pos) const {
	if (Dungeon::level == nullptr || pos < 0) return false;
	const auto& cells = Dungeon::level->pit;
	const size_t idx = static_cast<size_t>(pos);
	return idx < cells.size() && cells[idx] != 0;
}

// Java: protected int getTileVisual(int pos, int tile, boolean flat) (:54-125)
int WallOcclusionTilemap::getTileVisual(int pos, int tile, bool flat) {
	(void)flat;  // Java ignores it.

	if (Dungeon::level == nullptr || !Dungeon::level->insideMap(pos) ||
	    !discoverableAt(pos)) {
		return CLEARED;
	}

	int curr = EMPTY;
	if (DungeonTileSheet::doorTile(tile)) {
		const int region = (Dungeon::depth - 1) % 5 + 1;
		if (wall(pos - 1) && wall(pos + 1)) {
			curr = DOOR_HORIZ + 8 * region;
		} else {
			curr = DOOR_VERT + 8 * region;
		}

	} else if (!DungeonTileSheet::wallStitcheable(tile) && !pitAt(pos)) {
		// branch for above wall
		// we specifically skip this for alchemy pots to preserve their
		// passthrough to water layer
		if (wall(pos - mapWidth) && mapAt(pos) != Terrain::ALCHEMY) {
			curr += WALL_ABOVE;

			// left
			if (wall(pos - 1)) {
				curr += WALL_LEFT;
			} else if (wall(pos + mapWidth - 1)) {
				curr += WALL_LEFT_BELOW;
			}

			// right
			if (wall(pos + 1)) {
				curr += WALL_RIGHT;
			} else if (wall(pos + mapWidth + 1)) {
				curr += WALL_RIGHT_BELOW;
			}

			// more cases for no wall above
		} else {
			// left
			if (wall(pos - 1)) {
				curr += WALL_LEFT;
			} else if (wall(pos + mapWidth - 1)) {
				if (wall(pos - mapWidth - 1)) {
					curr += WALL_LEFT_BOTH;
				} else {
					curr += WALL_LEFT_BELOW;
				}
			} else if (wall(pos - mapWidth - 1)) {
				curr += WALL_LEFT_ABOVE;
			}

			// right
			if (wall(pos + 1)) {
				curr += WALL_RIGHT;
			} else if (wall(pos + mapWidth + 1)) {
				if (wall(pos - mapWidth + 1)) {
					curr += WALL_RIGHT_BOTH;
				} else {
					curr += WALL_RIGHT_BELOW;
				}
			} else if (wall(pos - mapWidth + 1)) {
				curr += WALL_RIGHT_ABOVE;
			}
		}

	} else {
		curr = EMPTY;
	}
	return curr;
}

// Java: private boolean wall(int cell) (:127-129)
bool WallOcclusionTilemap::wall(int cell) {
	return DungeonTileSheet::wallStitcheable(mapAt(cell));
}

// Java: private boolean door(int cell) (:131-133)
bool WallOcclusionTilemap::door(int cell) {
	return DungeonTileSheet::doorTile(mapAt(cell));
}

}  // namespace tiles
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
