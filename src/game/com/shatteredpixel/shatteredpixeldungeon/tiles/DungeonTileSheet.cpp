// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.tiles.DungeonTileSheet (SPN v4.0.3),
// level-generation subset. See DungeonTileSheet.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTileSheet.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace tiles {

using levels::Terrain;

// The final content of Java's directVisuals for the entries that can make
// `directVisuals.get(tile, CHASM) < CHASM` true or false. Every other terrain
// is absent from the map and takes the CHASM default.
//
// NOTE: Java fills directVisuals in a static block (:420-444) and never mutates
// it afterwards, so this switch is the same table.
int DungeonTileSheet::directVisual(int tile) {
	switch (tile) {
	case Terrain::EMPTY:
		return FLOOR;
	case Terrain::GRASS:
		return GRASS;
	case Terrain::EMPTY_WELL:
		return EMPTY_WELL;
	case Terrain::ENTRANCE:
		return ENTRANCE;
	case Terrain::EXIT:
		return EXIT;
	case Terrain::EMBERS:
		return EMBERS;
	case Terrain::PEDESTAL:
		return PEDESTAL;
	case Terrain::EMPTY_SP:
		return FLOOR_SP;
	case Terrain::ENTRANCE_SP:
		return ENTRANCE_SP;
	case Terrain::SECRET_TRAP:
	case Terrain::TRAP:
	case Terrain::INACTIVE_TRAP:
	case Terrain::CUSTOM_DECO:
	case Terrain::CUSTOM_DECO_EMPTY:
		// Java: directVisuals.put(..., directVisuals.get(Terrain.EMPTY)).
		return FLOOR;
	case Terrain::CUSTOM_DECO_WTR:
		return WATER;
	case Terrain::EMPTY_DECO:
		return FLOOR_DECO;
	case Terrain::LOCKED_EXIT:
		return LOCKED_EXIT;
	case Terrain::UNLOCKED_EXIT:
		return UNLOCKED_EXIT;
	case Terrain::WELL:
		return WELL;
	default:
		return CHASM;
	}
}

// Java: public static boolean floorTile(int tile) {
//     return tile == Terrain.WATER || directVisuals.get(tile, CHASM) < CHASM; }
bool DungeonTileSheet::floorTile(int tile) {
	return tile == Terrain::WATER || directVisual(tile) < CHASM;
}

// Java: public static boolean wallStitcheable(int tile) -- linear scan of the
// int[] {:244-247} in declaration order.
bool DungeonTileSheet::wallStitcheable(int tile) {
	const int stitcheable[] = {Terrain::WALL,       Terrain::WALL_DECO,
	                           Terrain::SECRET_DOOR, Terrain::LOCKED_EXIT,
	                           Terrain::UNLOCKED_EXIT, Terrain::BOOKSHELF,
	                           NULL_TILE};
	for (const int i : stitcheable) {
		if (tile == i) return true;
	}
	return false;
}

}  // namespace tiles
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
