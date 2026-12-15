// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.tiles.DungeonTileSheet (SPN v4.0.3).
// See DungeonTileSheet.h for what is ported and what is not.
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTileSheet.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace tiles {

using levels::Terrain;
using spd::game::com::watabou::utils::Random;

// The final content of Java's directVisuals for the entries that can make
// `directVisuals.get(tile, CHASM) < CHASM` true or false. Every other terrain
// is absent from the map and takes the CHASM default.
//
// NOTE: Java fills directVisuals in a static block (:420-444) and never mutates
// it afterwards, so this switch is the same table. The duplicated
// `put(EMPTY_DECO, FLOOR_DECO)` line in Java is one case here.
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

// Java: private static int[] doorTiles = new int[]{ Terrain.DOOR,
//     Terrain.LOCKED_DOOR, Terrain.HERO_LKD_DR, Terrain.CRYSTAL_DOOR,
//     Terrain.OPEN_DOOR }; (:292-294)
// Java: public static boolean doorTile(int tile) (:296-301)
bool DungeonTileSheet::doorTile(int tile) {
	const int doorTiles[] = {Terrain::DOOR, Terrain::LOCKED_DOOR,
	                         Terrain::HERO_LKD_DR, Terrain::CRYSTAL_DOOR,
	                         Terrain::OPEN_DOOR};
	for (const int i : doorTiles) {
		if (tile == i) return true;
	}
	return false;
}

// Java: public static int getRaisedWallTile(int tile, int pos, int right,
//                                           int below, int left) (:256-271)
int DungeonTileSheet::getRaisedWallTile(int tile, int pos, int right,
                                        int below, int left) {
	int result;

	if (below == -1 || wallStitcheable(below)) {
		return -1;
	} else if (doorTile(below)) {
		result = RAISED_WALL_DOOR;
	} else if (tile == Terrain::WALL || tile == Terrain::SECRET_DOOR) {
		result = RAISED_WALL;
	} else if (tile == Terrain::WALL_DECO) {
		result = RAISED_WALL_DECO;
	} else if (tile == Terrain::BOOKSHELF) {
		result = RAISED_WALL_BOOKSHELF;
	} else {
		return -1;
	}

	result = getVisualWithAlts(result, pos);

	if (!wallStitcheable(right)) result += 1;
	if (!wallStitcheable(left)) result += 2;
	return result;
}

// Java: public static int getRaisedDoorTile(int tile, int below) (:282-290)
int DungeonTileSheet::getRaisedDoorTile(int tile, int below) {
	if (wallStitcheable(below)) {
		return RAISED_DOOR_SIDEWAYS;
	} else if (tile == Terrain::DOOR) {
		return DungeonTileSheet::RAISED_DOOR;
	} else if (tile == Terrain::OPEN_DOOR) {
		return DungeonTileSheet::RAISED_DOOR_OPEN;
	} else if (tile == Terrain::LOCKED_DOOR) {
		return DungeonTileSheet::RAISED_DOOR_LOCKED;
	} else if (tile == Terrain::HERO_LKD_DR) {
		return DungeonTileSheet::RAISED_DOOR_LOCKED;
	} else if (tile == Terrain::CRYSTAL_DOOR) {
		return DungeonTileSheet::RAISED_DOOR_CRYSTAL;
	} else {
		return -1;
	}
}

// Java: public static int stitchInternalWallTile(int tile, int right,
//     int rightBelow, int below, int leftBelow, int left) (:339-352)
int DungeonTileSheet::stitchInternalWallTile(int tile, int right,
                                            int rightBelow, int below,
                                            int leftBelow, int left) {
	int result;

	if (tile == Terrain::BOOKSHELF || below == Terrain::BOOKSHELF) {
		result = WALL_INTERNAL_WOODEN;
		// TODO currently this line only triggers on mining floors, do we want
		// to make it universal?
	} else if (Dungeon::branch == 1 && tile == Terrain::WALL_DECO) {
		result = WALL_INTERNAL_DECO;
	} else {
		result = WALL_INTERNAL;
	}

	if (!wallStitcheable(right)) result += 1;
	if (!wallStitcheable(rightBelow)) result += 2;
	if (!wallStitcheable(leftBelow)) result += 4;
	if (!wallStitcheable(left)) result += 8;
	return result;
}

// Java: public static int stitchWallOverhangTile(int tile, int rightBelow,
//                                                int below, int leftBelow)
// (:365-381)
int DungeonTileSheet::stitchWallOverhangTile(int tile, int rightBelow,
                                            int below, int leftBelow) {
	int visual;
	if (tile == Terrain::OPEN_DOOR) {
		visual = DOOR_SIDEWAYS_OVERHANG;
	} else if (tile == Terrain::DOOR) {
		visual = DOOR_SIDEWAYS_OVERHANG_CLOSED;
	} else if (tile == Terrain::LOCKED_DOOR) {
		visual = DOOR_SIDEWAYS_OVERHANG_LOCKED;
	} else if (tile == Terrain::HERO_LKD_DR) {
		visual = DOOR_SIDEWAYS_OVERHANG_LOCKED;
	} else if (tile == Terrain::CRYSTAL_DOOR) {
		visual = DOOR_SIDEWAYS_OVERHANG_CRYSTAL;
		// TODO currently this line only triggers on mining floors, do we want
		// to make it universal?
	} else if (Dungeon::branch == 1 && below == Terrain::WALL_DECO) {
		visual = WALL_OVERHANG_DECO;
	} else if (below == Terrain::BOOKSHELF) {
		visual = WALL_OVERHANG_WOODEN;
	} else {
		visual = WALL_OVERHANG;
	}

	if (!wallStitcheable(rightBelow)) visual += 1;
	if (!wallStitcheable(leftBelow)) visual += 2;

	return visual;
}

namespace {

// Java: private static class tileAlt { float[] chances; int[] alts; }
// (:492-499) and SparseArray<tileAlt> tileAltVisuals (:501-524).
//
// The table is immutable in this port: updateAltVariants() only adds
// MiningLevel entries and is not ported (see the header). Two chances/alts
// are the Java maximum outside the mining table, so the struct is fixed-size.
struct TileAlt {
	int count;
	float chances[2];
	int alts[2];
};

TileAlt altFor(int visual) {
	switch (visual) {
	case DungeonTileSheet::FLOOR:
		return {2, {52.5f, 5.0f},
		        {DungeonTileSheet::FLOOR_ALT_1, DungeonTileSheet::FLOOR_ALT_2}};
	case DungeonTileSheet::GRASS:
		// Java puts GRASS twice with the same entry; one case is the same map.
		return {1, {50.0f, 0.0f}, {DungeonTileSheet::GRASS_ALT, 0}};
	case DungeonTileSheet::FLAT_WALL:
		return {1, {50.0f, 0.0f}, {DungeonTileSheet::FLAT_WALL_ALT, 0}};
	case DungeonTileSheet::EMBERS:
		return {1, {50.0f, 0.0f}, {DungeonTileSheet::EMBERS_ALT, 0}};
	case DungeonTileSheet::FLAT_WALL_DECO:
		return {1, {50.0f, 0.0f}, {DungeonTileSheet::FLAT_WALL_DECO_ALT, 0}};
	case DungeonTileSheet::FLOOR_SP:
		return {1, {50.0f, 0.0f}, {DungeonTileSheet::FLOOR_SP_ALT, 0}};
	case DungeonTileSheet::FLOOR_DECO:
		return {1, {50.0f, 0.0f}, {DungeonTileSheet::FLOOR_DECO_ALT, 0}};
	case DungeonTileSheet::FLAT_BOOKSHELF:
		return {1, {50.0f, 0.0f}, {DungeonTileSheet::FLAT_BOOKSHELF_ALT, 0}};
	case DungeonTileSheet::FLAT_HIGH_GRASS:
		return {1, {50.0f, 0.0f}, {DungeonTileSheet::FLAT_HIGH_GRASS_ALT, 0}};
	case DungeonTileSheet::FLAT_FURROWED_GRASS:
		return {1, {50.0f, 0.0f},
		        {DungeonTileSheet::FLAT_FURROWED_ALT, 0}};
	case DungeonTileSheet::RAISED_WALL:
		return {1, {50.0f, 0.0f}, {DungeonTileSheet::RAISED_WALL_ALT, 0}};
	case DungeonTileSheet::RAISED_WALL_DECO:
		return {1, {50.0f, 0.0f}, {DungeonTileSheet::RAISED_WALL_DECO_ALT, 0}};
	case DungeonTileSheet::RAISED_WALL_BOOKSHELF:
		return {1, {50.0f, 0.0f},
		        {DungeonTileSheet::RAISED_WALL_BOOKSHELF_ALT, 0}};
	case DungeonTileSheet::RAISED_HIGH_GRASS:
		return {1, {50.0f, 0.0f},
		        {DungeonTileSheet::RAISED_HIGH_GRASS_ALT, 0}};
	case DungeonTileSheet::RAISED_FURROWED_GRASS:
		return {1, {50.0f, 0.0f},
		        {DungeonTileSheet::RAISED_FURROWED_ALT, 0}};
	case DungeonTileSheet::HIGH_GRASS_OVERHANG:
		return {1, {50.0f, 0.0f},
		        {DungeonTileSheet::HIGH_GRASS_OVERHANG_ALT, 0}};
	case DungeonTileSheet::FURROWED_OVERHANG:
		return {1, {50.0f, 0.0f},
		        {DungeonTileSheet::FURROWED_OVERHANG_ALT, 0}};
	default:
		return {0, {0.0f, 0.0f}, {0, 0}};
	}
}

}  // namespace

// Java: public static byte[] tileVariance; (:478)
std::vector<int8_t> DungeonTileSheet::tileVariance;

// Java: public static void setupVariance(int size, long seed) (:480-490)
void DungeonTileSheet::setupVariance(int size, int64_t seed) {
	// Java: new byte[size] throws NegativeArraySizeException.
	SPD_ASSERT(size >= 0, "DungeonTileSheet::setupVariance: negative size");
	if (size < 0) return;

	Random::pushGenerator(seed);

	tileVariance.assign(static_cast<size_t>(size), 0);
	for (size_t i = 0; i < tileVariance.size(); i++) {
		tileVariance[i] = static_cast<int8_t>(Random::Int(100));
	}

	Random::popGenerator();
	// SEAM: updateAltVariants() (:526-540) only adds MiningLevel/Blacksmith
	// visuals, and both classes are unported. The base alt table above is
	// complete for every other level.
}

// Java: public static int getVisualWithAlts(int visual, int pos) (:544-554)
int DungeonTileSheet::getVisualWithAlts(int visual, int pos) {
	const TileAlt alts = altFor(visual);
	if (alts.count == 0) return visual;

	// Java indexes tileVariance unchecked (ArrayIndexOutOfBoundsException).
	// With exceptions disabled an unset/short variance array keeps the base
	// visual, the same out-of-range policy DungeonTilemap uses.
	SPD_ASSERT(pos >= 0 && static_cast<size_t>(pos) < tileVariance.size(),
	           "DungeonTileSheet::getVisualWithAlts: tileVariance not set up");
	if (pos < 0 || static_cast<size_t>(pos) >= tileVariance.size()) {
		return visual;
	}

	for (int i = 0; i < alts.count; i++) {
		if (static_cast<float>(tileVariance[static_cast<size_t>(pos)]) <
		    alts.chances[i]) {
			visual = alts.alts[i];
		}
	}
	return visual;
}

// Java: directFlatVisuals (:447-471). Java's Integer null is NULL_TILE (-1)
// here; the duplicated MINE_CRYSTAL/MINE_BOULDER ids are Java's too.
int DungeonTileSheet::directFlatVisual(int tile) {
	switch (tile) {
	case Terrain::WALL:
		return FLAT_WALL;
	case Terrain::DOOR:
		return FLAT_DOOR;
	case Terrain::OPEN_DOOR:
		return FLAT_DOOR_OPEN;
	case Terrain::LOCKED_DOOR:
		return FLAT_DOOR_LOCKED;
	case Terrain::HERO_LKD_DR:
		return FLAT_DOOR_LOCKED;
	case Terrain::CRYSTAL_DOOR:
		return FLAT_DOOR_CRYSTAL;
	case Terrain::WALL_DECO:
		return FLAT_WALL_DECO;
	case Terrain::BOOKSHELF:
		return FLAT_BOOKSHELF;
	case Terrain::ALCHEMY:
		return FLAT_ALCHEMY_POT;
	case Terrain::BARRICADE:
		return FLAT_BARRICADE;
	case Terrain::HIGH_GRASS:
		return FLAT_HIGH_GRASS;
	case Terrain::FURROWED_GRASS:
		return FLAT_FURROWED_GRASS;
	case Terrain::STATUE:
		return FLAT_STATUE;
	case Terrain::STATUE_SP:
		return FLAT_STATUE_SP;
	case Terrain::REGION_DECO:
		return FLAT_REGION_DECO;
	case Terrain::REGION_DECO_ALT:
		return FLAT_REGION_DECO_ALT;
	case Terrain::MINE_CRYSTAL:
		return FLAT_MINE_CRYSTAL;
	case Terrain::MINE_BOULDER:
		return FLAT_MINE_BOULDER;
	case Terrain::SECRET_DOOR:
		// Java: directFlatVisuals.get(Terrain.WALL).
		return FLAT_WALL;
	default:
		return NULL_TILE;
	}
}

}  // namespace tiles
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
