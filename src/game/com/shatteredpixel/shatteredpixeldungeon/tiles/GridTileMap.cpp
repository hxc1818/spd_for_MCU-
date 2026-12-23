// SPD C++17 port --
// com.shatteredpixel.shatteredpixeldungeon.tiles.GridTileMap. See the header.
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/GridTileMap.h"

#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDSettings.h"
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

// Java: public GridTileMap() (:31-35). The texture comes from the caller
// instead of Assets (see the header).
GridTileMap::GridTileMap(const spd::Ref<Texture>& tex) : DungeonTilemap(tex) {
	SPD_ASSERT(Dungeon::level != nullptr, "GridTileMap: no Dungeon.level");
	if (Dungeon::level == nullptr) return;

	// Java: map( Dungeon.level.map, Dungeon.level.width() );
	const std::vector<int> cells(Dungeon::level->map.begin(),
	                            Dungeon::level->map.end());
	map(cells, Dungeon::level->width());
}

// Java: @Override public synchronized void updateMap() (:39-43)
void GridTileMap::updateMap() {
	gridSetting = SPDSettings::visualGrid();
	DungeonTilemap::updateMap();
}

// Java: @Override protected int getTileVisual(int pos, int tile,
//                                             boolean flat) (:45-62)
int GridTileMap::getTileVisual(int pos, int tile, bool flat) {
	(void)flat;
	if (gridSetting == -1 ||
	    (pos % mapWidth) % 2 != (pos / mapWidth) % 2) {
		return -1;
	} else if (DungeonTileSheet::floorTile(tile) ||
	           tile == levels::Terrain::HIGH_GRASS ||
	           tile == levels::Terrain::FURROWED_GRASS) {
		return gridSetting;
	} else if (DungeonTileSheet::doorTile(tile)) {
		if (DungeonTileSheet::wallStitcheable(mapAt(pos - mapWidth))) {
			return 12 + gridSetting;
		} else if (tile == levels::Terrain::OPEN_DOOR) {
			return 8 + gridSetting;
		} else {
			return 4 + gridSetting;
		}
	} else {
		return -1;
	}
}

// Java indexes map[] unchecked. map_ is a std::vector, so an out-of-range read
// is undefined behaviour; after an assertion it reads as -1 ("nothing there").
int GridTileMap::mapAt(int pos) const {
	SPD_ASSERT(pos >= 0 && static_cast<size_t>(pos) < map_.size(),
	           "GridTileMap: map index out of range");
	if (pos < 0 || static_cast<size_t>(pos) >= map_.size()) return -1;
	return map_[static_cast<size_t>(pos)];
}

}  // namespace tiles
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
