// SPD C++17 port --
// com.shatteredpixel.shatteredpixeldungeon.tiles.DungeonWallsTilemap. See the
// header.
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonWallsTilemap.h"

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

// Java: public static HashSet<Integer> skipCells = new HashSet<>(); (:31)
spd::HashSet<int> DungeonWallsTilemap::skipCells;

// Java: public DungeonWallsTilemap() (:33-37). The texture comes from the
// caller instead of Dungeon.level.tilesTex() + Assets (see the header).
DungeonWallsTilemap::DungeonWallsTilemap(const spd::Ref<Texture>& tex)
    : DungeonTilemap(tex) {
	// Java: skipCells.clear();
	skipCells.clear();

	// Java: map( Dungeon.level.map, Dungeon.level.width() );
	SPD_ASSERT(Dungeon::level != nullptr,
	           "DungeonWallsTilemap: no Dungeon.level");
	if (Dungeon::level == nullptr) return;

	// Level::map is std::vector<int32_t> while Tilemap::map takes
	// std::vector<int>: they are the same type only where int32_t is int, so
	// convert instead of relying on the host.
	const std::vector<int> cells(Dungeon::level->map.begin(),
	                            Dungeon::level->map.end());
	map(cells, Dungeon::level->width());
}

// Java indexes map[] unchecked. map_ is a std::vector, so an out-of-range read
// is undefined behaviour; after an assertion it reads as -1 ("nothing there"),
// the same value the map-edge code already passes.
int DungeonWallsTilemap::mapAt(int pos) const {
	SPD_ASSERT(pos >= 0 && static_cast<size_t>(pos) < map_.size(),
	           "DungeonWallsTilemap: map index out of range");
	if (pos < 0 || static_cast<size_t>(pos) >= map_.size()) return -1;
	return map_[static_cast<size_t>(pos)];
}

// Java: @Override protected int getTileVisual(int pos, int tile, boolean flat)
// (:39-120)
int DungeonWallsTilemap::getTileVisual(int pos, int tile, bool flat) {
	if (flat) return -1;

	if (DungeonTileSheet::wallStitcheable(tile)) {
		if (pos + mapWidth < size &&
		    !DungeonTileSheet::wallStitcheable(mapAt(pos + mapWidth))) {
			// Java re-reads map[pos + mapWidth] for each comparison; the
			// value cannot change in between.
			const int below = mapAt(pos + mapWidth);
			if (below == Terrain::DOOR) {
				return DungeonTileSheet::DOOR_SIDEWAYS;
			} else if (below == Terrain::LOCKED_DOOR) {
				return DungeonTileSheet::DOOR_SIDEWAYS_LOCKED;
			} else if (below == Terrain::HERO_LKD_DR) {
				return DungeonTileSheet::DOOR_SIDEWAYS_LOCKED;
			} else if (below == Terrain::CRYSTAL_DOOR) {
				return DungeonTileSheet::DOOR_SIDEWAYS_CRYSTAL;
			} else if (below == Terrain::OPEN_DOOR) {
				return DungeonTileSheet::NULL_TILE;
			}

		} else {
			return DungeonTileSheet::stitchInternalWallTile(
			    tile, (pos + 1) % mapWidth != 0 ? mapAt(pos + 1) : -1,
			    (pos + 1) % mapWidth != 0 && pos + mapWidth < size
			        ? mapAt(pos + 1 + mapWidth)
			        : -1,
			    pos + mapWidth < size ? mapAt(pos + mapWidth) : -1,
			    pos % mapWidth != 0 && pos + mapWidth < size
			        ? mapAt(pos - 1 + mapWidth)
			        : -1,
			    pos % mapWidth != 0 ? mapAt(pos - 1) : -1);
		}
	}

	if (skipCells.contains(pos)) {
		return -1;
	}

	if (mapAt(pos) == Terrain::LOCKED_EXIT ||
	    mapAt(pos) == Terrain::UNLOCKED_EXIT) {
		return DungeonTileSheet::EXIT_UNDERHANG;
	} else if (pos + mapWidth < size &&
	           DungeonTileSheet::wallStitcheable(mapAt(pos + mapWidth))) {
		return DungeonTileSheet::stitchWallOverhangTile(
		    tile, (pos + 1) % mapWidth != 0 ? mapAt(pos + 1 + mapWidth) : -1,
		    mapAt(pos + mapWidth),
		    pos % mapWidth != 0 ? mapAt(pos - 1 + mapWidth) : -1);
	}

	// Java repeats `Dungeon.level.insideMap(pos)` before every door/statue/
	// deco overhang test. insideMap is pure, so it is evaluated once.
	// insideMap(pos) also guarantees pos + mapWidth is in range.
	const bool inside =
	    Dungeon::level != nullptr && Dungeon::level->insideMap(pos);

	if (inside && mapAt(pos + mapWidth) == Terrain::DOOR) {
		return DungeonTileSheet::DOOR_OVERHANG;
	} else if (inside && mapAt(pos + mapWidth) == Terrain::LOCKED_DOOR) {
		return DungeonTileSheet::DOOR_OVERHANG;
	} else if (inside && mapAt(pos + mapWidth) == Terrain::HERO_LKD_DR) {
		return DungeonTileSheet::DOOR_OVERHANG;
	} else if (inside && mapAt(pos + mapWidth) == Terrain::OPEN_DOOR) {
		return DungeonTileSheet::DOOR_OVERHANG_OPEN;
	} else if (inside && mapAt(pos + mapWidth) == Terrain::CRYSTAL_DOOR) {
		return DungeonTileSheet::DOOR_OVERHANG_CRYSTAL;
	} else if (pos + mapWidth < size &&
	           mapAt(pos + mapWidth) == Terrain::STATUE) {
		return DungeonTileSheet::STATUE_OVERHANG;
	} else if (pos + mapWidth < size &&
	           mapAt(pos + mapWidth) == Terrain::STATUE_SP) {
		return DungeonTileSheet::STATUE_SP_OVERHANG;
	} else if (pos + mapWidth < size &&
	           mapAt(pos + mapWidth) == Terrain::REGION_DECO) {
		return DungeonTileSheet::REGION_DECO_OVERHANG;
	} else if (pos + mapWidth < size &&
	           mapAt(pos + mapWidth) == Terrain::REGION_DECO_ALT) {
		return DungeonTileSheet::REGION_DECO_ALT_OVERHANG;
	} else if (pos + mapWidth < size &&
	           mapAt(pos + mapWidth) == Terrain::MINE_CRYSTAL) {
		return DungeonTileSheet::getVisualWithAlts(
		    DungeonTileSheet::MINE_CRYSTAL_OVERHANG_BLUE, pos + mapWidth);
	} else if (pos + mapWidth < size &&
	           mapAt(pos + mapWidth) == Terrain::MINE_BOULDER) {
		return DungeonTileSheet::getVisualWithAlts(
		    DungeonTileSheet::MINE_BOULDER_OVERHANG, pos + mapWidth);
	} else if (pos + mapWidth < size &&
	           mapAt(pos + mapWidth) == Terrain::ALCHEMY) {
		return DungeonTileSheet::ALCHEMY_POT_OVERHANG;
	} else if (pos + mapWidth < size &&
	           mapAt(pos + mapWidth) == Terrain::BARRICADE) {
		return DungeonTileSheet::BARRICADE_OVERHANG;
	} else if (pos + mapWidth < size &&
	           mapAt(pos + mapWidth) == Terrain::HIGH_GRASS) {
		return DungeonTileSheet::getVisualWithAlts(
		    DungeonTileSheet::HIGH_GRASS_OVERHANG, pos + mapWidth);
	} else if (pos + mapWidth < size &&
	           mapAt(pos + mapWidth) == Terrain::FURROWED_GRASS) {
		return DungeonTileSheet::getVisualWithAlts(
		    DungeonTileSheet::FURROWED_OVERHANG, pos + mapWidth);
	}

	return -1;
}

// Java: @Override public boolean overlapsPoint( float x, float y ) (:123-125)
bool DungeonWallsTilemap::overlapsPoint(float x, float y) const {
	(void)x;
	(void)y;
	// Java: return true;
	return true;
}

// Java: @Override public boolean overlapsScreenPoint( int x, int y ) (:128-130)
bool DungeonWallsTilemap::overlapsScreenPoint(int x, int y) {
	(void)x;
	(void)y;
	// Java: return true;
	return true;
}

}  // namespace tiles
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
