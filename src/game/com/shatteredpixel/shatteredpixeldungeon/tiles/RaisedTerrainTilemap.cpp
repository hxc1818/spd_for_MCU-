// SPD C++17 port --
// com.shatteredpixel.shatteredpixeldungeon.tiles.RaisedTerrainTilemap. See the
// header.
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/RaisedTerrainTilemap.h"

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

// Java: public static HashSet<Integer> skipCells = new HashSet<>(); (:38)
spd::HashSet<int> RaisedTerrainTilemap::skipCells;

// Java: public RaisedTerrainTilemap() (:32-36). The texture comes from the
// caller instead of Assets (see the header).
RaisedTerrainTilemap::RaisedTerrainTilemap(const spd::Ref<Texture>& tex)
    : DungeonTilemap(tex) {
	// Java: skipCells.clear();
	skipCells.clear();

	// Java: map( Dungeon.level.map, Dungeon.level.width() );
	SPD_ASSERT(Dungeon::level != nullptr,
	           "RaisedTerrainTilemap: no Dungeon.level");
	if (Dungeon::level == nullptr) return;

	const std::vector<int> cells(Dungeon::level->map.begin(),
	                            Dungeon::level->map.end());
	map(cells, Dungeon::level->width());
}

// Java indexes map[] unchecked (AIOOBE at the map edge). The port's map_ is a
// std::vector, so mapAt() asserts and reads as -1 out of range.
int RaisedTerrainTilemap::mapAt(int pos) const {
	SPD_ASSERT(pos >= 0 && static_cast<size_t>(pos) < map_.size(),
	           "RaisedTerrainTilemap: map index out of range");
	if (pos < 0 || static_cast<size_t>(pos) >= map_.size()) return -1;
	return map_[static_cast<size_t>(pos)];
}

// Java: @Override protected int getTileVisual(int pos, int tile,
//                                             boolean flat) (:40-69)
int RaisedTerrainTilemap::getTileVisual(int pos, int tile, bool flat) {
	if (flat) return -1;

	if (skipCells.contains(pos)) {
		return -1;
	}

	// Java: int region = (Dungeon.depth-1)/5; int regionOffset = region*8;
	const int region = (Dungeon::depth - 1) / 5;
	const int regionOffset = region * 8;

	if (tile == Terrain::HIGH_GRASS) {
		if (DungeonTileSheet::getVisualWithAlts(
		        DungeonTileSheet::RAISED_HIGH_GRASS,
		        pos) == DungeonTileSheet::RAISED_HIGH_GRASS_ALT) {
			return regionOffset + 2;
		}
		return regionOffset;
	} else if (tile == Terrain::FURROWED_GRASS) {
		if (DungeonTileSheet::getVisualWithAlts(
		        DungeonTileSheet::RAISED_FURROWED_GRASS,
		        pos) == DungeonTileSheet::RAISED_FURROWED_ALT) {
			return regionOffset + 1 + 2;
		}
		return regionOffset + 1;
	} else if (DungeonTileSheet::doorTile(tile) && wall(pos - 1) &&
	           wall(pos + 1)) {
		return regionOffset + 4;
	}

	return -1;
}

// Java: private boolean wall(int cell) (:71-73)
bool RaisedTerrainTilemap::wall(int cell) {
	return DungeonTileSheet::wallStitcheable(mapAt(cell));
}

}  // namespace tiles
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
