// SPD C++17 port --
// com.shatteredpixel.shatteredpixeldungeon.tiles.DungeonTerrainTilemap. See the
// header.
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTerrainTilemap.h"

#include <cstring>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTileSheet.h"
#include "game/com/watabou/utils/PathFinder.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace tiles {

using levels::Terrain;
using spd::game::com::watabou::noosa::Image;
using spd::game::com::watabou::noosa::Texture;
using spd::game::com::watabou::utils::PathFinder;
using spd::game::com::watabou::utils::RectF;

namespace {

// Java: DungeonTileSheet.MINING_LEVEL's dotted name. Dungeon.cpp and Level.cpp
// each keep their own copy of this constant; this is the same idiom.
const char* const MINING_LEVEL =
    "com.shatteredpixel.shatteredpixeldungeon.levels.MiningLevel";

// Java: DungeonTileSheet.directVisuals.get(tile, -1) in DungeonTerrainTilemap
// (:44). The ported DungeonTileSheet only exposes directVisual(), which is
// Java's get(tile, CHASM) lookup used by floorTile(). No directVisuals entry
// maps to CHASM itself, so CHASM means "absent from the table" here.
int directVisualOrNone(int tile) {
	const int visual = DungeonTileSheet::directVisual(tile);
	return visual == DungeonTileSheet::CHASM ? -1 : visual;
}

// ---- SEAM: DungeonTileSheet's water/chasm stitchers ------------------------
// DungeonTileSheet is outside this work's file set and its waterStitcheable()/
// stitchWaterTile()/chasmStitcheable/stitchChasmTile() are not ported yet
// (see its header). The Java tables and arithmetic are copied here verbatim so
// DungeonTerrainTilemap keeps its exact visuals; move them to DungeonTileSheet
// when that class grows them.

// Java: public static HashSet<Integer> waterStitcheable (:149-157)
bool waterStitcheable(int tile) {
	// Java: alt region deco has different visuals per region, is stitcheable
	// in demon halls (:159-166).
	if (tile == Terrain::REGION_DECO_ALT) {
		return Dungeon::depth > 20;
	}
	switch (tile) {
	case Terrain::EMPTY:
	case Terrain::GRASS:
	case Terrain::EMPTY_WELL:
	case Terrain::ENTRANCE:
	case Terrain::EXIT:
	case Terrain::EMBERS:
	case Terrain::BARRICADE:
	case Terrain::HIGH_GRASS:
	case Terrain::FURROWED_GRASS:
	case Terrain::SECRET_TRAP:
	case Terrain::TRAP:
	case Terrain::INACTIVE_TRAP:
	case Terrain::EMPTY_DECO:
	case Terrain::CUSTOM_DECO:
	case Terrain::WELL:
	case Terrain::STATUE:
	case Terrain::REGION_DECO:
	case Terrain::ALCHEMY:
	case Terrain::CUSTOM_DECO_EMPTY:
	case Terrain::MINE_CRYSTAL:
	case Terrain::MINE_BOULDER:
	case Terrain::DOOR:
	case Terrain::OPEN_DOOR:
	case Terrain::LOCKED_DOOR:
	case Terrain::HERO_LKD_DR:
	case Terrain::CRYSTAL_DOOR:
		return true;
	default:
		return false;
	}
}

// Java: public static int stitchWaterTile(int top, int right, int bottom,
//                                         int left) (:169-176)
// +1 for ground above, +2 for ground right, +4 for ground below,
// +8 for ground left.
int stitchWaterTile(int top, int right, int bottom, int left) {
	int result = DungeonTileSheet::WATER;
	if (waterStitcheable(top)) result += 1;
	if (waterStitcheable(right)) result += 2;
	if (waterStitcheable(bottom)) result += 4;
	if (waterStitcheable(left)) result += 8;
	return result;
}

// Java: SparseArray<Integer> chasmStitcheable + stitchChasmTile(int above)
// (:87-138). REGION_DECO_ALT is the depth-dependent special case.
int stitchChasmTile(int above) {
	if (above == Terrain::REGION_DECO_ALT) {
		if (Dungeon::depth <= 5) return DungeonTileSheet::CHASM_FLOOR_SP;
		if (Dungeon::depth <= 10) return DungeonTileSheet::CHASM;
		if (Dungeon::depth <= 20) return DungeonTileSheet::CHASM_FLOOR_SP;
		return DungeonTileSheet::CHASM_FLOOR;
	}
	switch (above) {
	// floor
	case Terrain::EMPTY:
	case Terrain::GRASS:
	case Terrain::EMBERS:
	case Terrain::EMPTY_WELL:
	case Terrain::HIGH_GRASS:
	case Terrain::FURROWED_GRASS:
	case Terrain::EMPTY_DECO:
	case Terrain::CUSTOM_DECO:
	case Terrain::WELL:
	case Terrain::STATUE:
	case Terrain::REGION_DECO:
	case Terrain::SECRET_TRAP:
	case Terrain::INACTIVE_TRAP:
	case Terrain::TRAP:
	case Terrain::BOOKSHELF:
	case Terrain::BARRICADE:
	case Terrain::PEDESTAL:
	case Terrain::CUSTOM_DECO_EMPTY:
	case Terrain::MINE_BOULDER:
	case Terrain::MINE_CRYSTAL:
		return DungeonTileSheet::CHASM_FLOOR;

	// special floor
	case Terrain::EMPTY_SP:
	case Terrain::STATUE_SP:
		return DungeonTileSheet::CHASM_FLOOR_SP;

	// wall
	case Terrain::WALL:
	case Terrain::DOOR:
	case Terrain::OPEN_DOOR:
	case Terrain::LOCKED_DOOR:
	case Terrain::HERO_LKD_DR:
	case Terrain::SECRET_DOOR:
	case Terrain::WALL_DECO:
		return DungeonTileSheet::CHASM_WALL;

	// water
	case Terrain::WATER:
		return DungeonTileSheet::CHASM_WATER;

	default:
		return DungeonTileSheet::CHASM;
	}
}

}  // namespace

// Java: public DungeonTerrainTilemap() (:34-40)
DungeonTerrainTilemap::DungeonTerrainTilemap(const spd::Ref<Texture>& tex)
    : DungeonTilemap(tex) {
	// Java: super(Dungeon.level.tilesTex()); map(Dungeon.level.map, width).
	SPD_ASSERT(Dungeon::level != nullptr,
	           "DungeonTerrainTilemap: no Dungeon.level");
	if (Dungeon::level == nullptr) return;

	const std::vector<int> cells(Dungeon::level->map.begin(),
	                            Dungeon::level->map.end());
	map(cells, Dungeon::level->width());

	// Java: instance = this;
	instance = this;
}

// Java indexes map[] unchecked. map_ is a std::vector, so an out-of-range read
// is undefined behaviour; after an assertion it reads as -1 ("nothing there").
int DungeonTerrainTilemap::mapAt(int pos) const {
	SPD_ASSERT(pos >= 0 && static_cast<size_t>(pos) < map_.size(),
	           "DungeonTerrainTilemap: map index out of range");
	if (pos < 0 || static_cast<size_t>(pos) >= map_.size()) return -1;
	return map_[static_cast<size_t>(pos)];
}

// Java: @Override protected int getTileVisual(int pos, int tile,
//                                             boolean flat) (:42-117)
int DungeonTerrainTilemap::getTileVisual(int pos, int tile, bool flat) {
	const int direct = directVisualOrNone(tile);
	if (direct != -1) {
		int visual = direct;
		// Java: Dungeon.level instanceof MiningLevel. -fno-rtti: the exact
		// dotted class name is the stand-in (see the header note).
		if (visual == DungeonTileSheet::FLOOR_DECO &&
		    Dungeon::level != nullptr &&
		    std::strcmp(Dungeon::level->javaClassName(), MINING_LEVEL) == 0) {
			// Java: for (int i : PathFinder.NEIGHBOURS4)
			//           if (map[pos + i] == Terrain.MINE_BOULDER) {
			//               visual = MINE_FLOOR_DECO_HEAVY; break; }
			for (const int i : PathFinder::NEIGHBOURS4) {
				if (mapAt(pos + i) == Terrain::MINE_BOULDER) {
					visual = DungeonTileSheet::MINE_FLOOR_DECO_HEAVY;
					break;
				}
			}
		}
		// Java: return DungeonTileSheet.getVisualWithAlts(visual, pos);
		return DungeonTileSheet::getVisualWithAlts(visual, pos);
	}

	if (tile == Terrain::WATER) {
		// Java indexes CIRCLE4 directly; it is empty until setMapSize().
		SPD_ASSERT(PathFinder::CIRCLE4.size() == 4,
		           "DungeonTerrainTilemap: PathFinder not initialised");
		if (PathFinder::CIRCLE4.size() != 4) return DungeonTileSheet::WATER;
		return stitchWaterTile(mapAt(pos + PathFinder::CIRCLE4[0]),
		                       mapAt(pos + PathFinder::CIRCLE4[1]),
		                       mapAt(pos + PathFinder::CIRCLE4[2]),
		                       mapAt(pos + PathFinder::CIRCLE4[3]));

	} else if (tile == Terrain::CHASM) {
		// Java: pos > mapWidth (strict), so the cell at pos == mapWidth
		// passes -1 even though it has a cell above it.
		return stitchChasmTile(pos > mapWidth ? mapAt(pos - mapWidth) : -1);
	}

	if (!flat) {
		if (DungeonTileSheet::doorTile(tile)) {
			return DungeonTileSheet::getRaisedDoorTile(tile,
			                                           mapAt(pos - mapWidth));

		} else if (DungeonTileSheet::wallStitcheable(tile)) {
			return DungeonTileSheet::getRaisedWallTile(
			    tile, pos, (pos + 1) % mapWidth != 0 ? mapAt(pos + 1) : -1,
			    pos + mapWidth < size ? mapAt(pos + mapWidth) : -1,
			    pos % mapWidth != 0 ? mapAt(pos - 1) : -1);

		} else if (tile == Terrain::STATUE) {
			return DungeonTileSheet::RAISED_STATUE;
		} else if (tile == Terrain::STATUE_SP) {
			return DungeonTileSheet::RAISED_STATUE_SP;
		} else if (tile == Terrain::REGION_DECO) {
			return DungeonTileSheet::RAISED_REGION_DECO;
		} else if (tile == Terrain::REGION_DECO_ALT) {
			return DungeonTileSheet::RAISED_REGION_DECO_ALT;
		} else if (tile == Terrain::MINE_CRYSTAL) {
			return DungeonTileSheet::getVisualWithAlts(
			    DungeonTileSheet::RAISED_MINE_CRYSTAL_BLUE_1, pos);
		} else if (tile == Terrain::MINE_BOULDER) {
			return DungeonTileSheet::getVisualWithAlts(
			    DungeonTileSheet::RAISED_MINE_BOULDER, pos);
		} else if (tile == Terrain::ALCHEMY) {
			return DungeonTileSheet::RAISED_ALCHEMY_POT;
		} else if (tile == Terrain::BARRICADE) {
			return DungeonTileSheet::RAISED_BARRICADE;
		} else if (tile == Terrain::HIGH_GRASS) {
			return DungeonTileSheet::getVisualWithAlts(
			    DungeonTileSheet::RAISED_HIGH_GRASS, pos);
		} else if (tile == Terrain::FURROWED_GRASS) {
			return DungeonTileSheet::getVisualWithAlts(
			    DungeonTileSheet::RAISED_FURROWED_GRASS, pos);
		} else {
			return DungeonTileSheet::NULL_TILE;
		}

	} else {
		// Java: directFlatVisuals.get(tile) returns Integer or null;
		// getVisualWithAlts(null, pos) would NPE. The port's
		// directFlatVisual() returns NULL_TILE for Java's null, and
		// getVisualWithAlts(-1) is -1, so a hole draws nothing instead.
		return DungeonTileSheet::getVisualWithAlts(
		    DungeonTileSheet::directFlatVisual(tile), pos);
	}
}

// Java: public static Image tile(int pos, int tile) (:119-123)
spd::Ref<Image> DungeonTerrainTilemap::tile(int pos, int tile) {
	SPD_ASSERT(instance != nullptr,
	           "DungeonTerrainTilemap::tile: no instance");
	if (instance == nullptr) return nullptr;

	// Java: Image img = new Image( instance.texture );
	spd::Ref<Image> img = spd::makeRef<Image>(instance->texture);
	// Java: img.frame( instance.tileset.get( instance.getTileVisual(
	//                                          pos, tile, true ) ) );
	const int visual = instance->getTileVisual(pos, tile, true);
	const RectF* frame = instance->tileset.get(visual);
	SPD_ASSERT(frame != nullptr,
	           "DungeonTerrainTilemap::tile: no film frame for the visual");
	if (frame != nullptr) img->frame(*frame);
	return img;
}

// Java: @Override protected boolean needsRender(int pos) (:125-128)
// Java calls super.needsRender(pos) virtually; C++ cannot -- Tilemap's method
// is not virtual, so this hides it (see the header note).
bool DungeonTerrainTilemap::needsRender(int pos) {
	if (!Tilemap::needsRender(pos)) return false;
	// Java: return super.needsRender(pos) && data[pos] != DungeonTileSheet.WATER;
	return data[static_cast<size_t>(pos)] != DungeonTileSheet::WATER;
}

}  // namespace tiles
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
