// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.tiles.DungeonTileSheet
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTileSheet.java
//
// PORTED:
//   * the whole tile-id constant space (:36-412), with the exact Java values;
//   * the level-generation predicates floorTile() (:178-180) and
//     wallStitcheable() (:249-254);
//   * the visual selection DungeonWallsTilemap and the other wall layers read:
//     doorTile() (:296-301), getRaisedWallTile() (:256-271),
//     getRaisedDoorTile() (:282-290), stitchInternalWallTile() (:339-352),
//     stitchWallOverhangTile() (:365-381), getVisualWithAlts() (:544-554) and
//     setupVariance() (:480-490);
//   * the directVisuals / directFlatVisuals tables (:419-471), exposed as
//     lookup functions (see the notes on directVisual/directFlatVisual).
//
// NOT PORTED (documented, not hidden):
//   * waterStitcheable()/stitchWaterTile() (:149-176) and
//     chasmStitcheable/stitchChasmTile() (:86-138): only DungeonTerrainTilemap
//     reads them, and it needs Assets (unported).
//   * updateAltVariants() (:526-540): it only adds MiningLevel visuals, and
//     MiningLevel/Blacksmith are unported. setupVariance() therefore stops
//     after filling tileVariance (see the .cpp).
//   * the RAISED_*/FLAT_* lookups of DungeonTerrainTilemap: the constants are
//     here, the tilemap is not.
//
// VALUES ARE LOAD-BEARING: the ids come from Java's xy(x,y) = (x-1) + 16*(y-1)
// and the CHASM comparison in floorTile() is an accident of that layout (e.g.
// LOCKED_EXIT is a "floor" visual id above CHASM, so floorTile is false for it).
// They are copied exactly, not re-derived.
#pragma once

#include <cstdint>
#include <vector>

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace tiles {

namespace detail {

// Java: private static int xy(int x, int y) (:38-41). Free constexpr so the
// class's own constants can use it (a member function is not usable in a
// constant expression inside the still-incomplete class).
constexpr int dsXy(int x, int y) { return (x - 1) + 16 * (y - 1); }

}  // namespace detail

class DungeonTileSheet {
public:
	// Java: private static final int WIDTH = 16; (:36)
	static constexpr int WIDTH = 16;
	// Java: public static final int NULL_TILE = -1; (:44)
	static constexpr int NULL_TILE = -1;

	// ---- Floor tiles (:52-79) -------------------------------------------
	static constexpr int GROUND = detail::dsXy(1, 1);
	static constexpr int FLOOR = GROUND + 0;
	static constexpr int FLOOR_DECO = GROUND + 1;
	static constexpr int GRASS = GROUND + 2;
	static constexpr int EMBERS = GROUND + 3;
	static constexpr int FLOOR_SP = GROUND + 4;
	static constexpr int MINE_FLOOR_DECO_HEAVY = GROUND + 5;
	static constexpr int FLOOR_ALT_1 = GROUND + 6;
	static constexpr int FLOOR_DECO_ALT = GROUND + 7;
	static constexpr int GRASS_ALT = GROUND + 8;
	static constexpr int EMBERS_ALT = GROUND + 9;
	static constexpr int FLOOR_SP_ALT = GROUND + 10;
	static constexpr int MINE_FLOOR_DECO_HEAVY_ALT = GROUND + 11;
	static constexpr int FLOOR_ALT_2 = GROUND + 12;

	static constexpr int ENTRANCE = GROUND + 16;
	static constexpr int EXIT = GROUND + 17;
	static constexpr int WELL = GROUND + 18;
	static constexpr int EMPTY_WELL = GROUND + 19;
	static constexpr int PEDESTAL = GROUND + 20;
	static constexpr int ENTRANCE_SP = GROUND + 22;

	static constexpr int CHASM = detail::dsXy(9, 2);
	// Chasm stitching visuals (the stitchers themselves are not ported).
	static constexpr int CHASM_FLOOR = CHASM + 1;
	static constexpr int CHASM_FLOOR_SP = CHASM + 2;
	static constexpr int CHASM_WALL = CHASM + 3;
	static constexpr int CHASM_WATER = CHASM + 4;

	// ---- Water tiles (:145) ---------------------------------------------
	static constexpr int WATER = detail::dsXy(1, 3);

	// ---- Flat tiles (:187-222) ------------------------------------------
	static constexpr int FLAT_WALLS = detail::dsXy(1, 4);
	static constexpr int FLAT_WALL = FLAT_WALLS + 0;
	static constexpr int FLAT_WALL_DECO = FLAT_WALLS + 1;
	static constexpr int FLAT_BOOKSHELF = FLAT_WALLS + 2;
	static constexpr int FLAT_WALL_ALT = FLAT_WALLS + 4;
	static constexpr int FLAT_WALL_DECO_ALT = FLAT_WALLS + 5;
	static constexpr int FLAT_BOOKSHELF_ALT = FLAT_WALLS + 6;
	static constexpr int FLAT_DOOR = FLAT_WALLS + 8;
	static constexpr int FLAT_DOOR_OPEN = FLAT_WALLS + 9;
	static constexpr int FLAT_DOOR_LOCKED = FLAT_WALLS + 10;
	static constexpr int FLAT_DOOR_CRYSTAL = FLAT_WALLS + 11;
	static constexpr int UNLOCKED_EXIT = FLAT_WALLS + 12;
	static constexpr int LOCKED_EXIT = FLAT_WALLS + 13;

	static constexpr int FLAT_OTHER = detail::dsXy(1, 5);
	static constexpr int FLAT_ALCHEMY_POT = FLAT_OTHER + 0;
	static constexpr int FLAT_BARRICADE = FLAT_OTHER + 1;
	static constexpr int FLAT_HIGH_GRASS = FLAT_OTHER + 2;
	static constexpr int FLAT_FURROWED_GRASS = FLAT_OTHER + 3;
	static constexpr int FLAT_HIGH_GRASS_ALT = FLAT_OTHER + 5;
	static constexpr int FLAT_FURROWED_ALT = FLAT_OTHER + 6;
	static constexpr int FLAT_STATUE = FLAT_OTHER + 8;
	static constexpr int FLAT_STATUE_SP = FLAT_OTHER + 9;
	static constexpr int FLAT_REGION_DECO = FLAT_OTHER + 10;
	static constexpr int FLAT_REGION_DECO_ALT = FLAT_OTHER + 11;
	static constexpr int FLAT_MINE_CRYSTAL = FLAT_OTHER + 12;
	static constexpr int FLAT_MINE_CRYSTAL_ALT = FLAT_OTHER + 13;
	static constexpr int FLAT_MINE_CRYSTAL_ALT_2 = FLAT_OTHER + 14;
	static constexpr int FLAT_MINE_BOULDER = FLAT_OTHER + 12;
	static constexpr int FLAT_MINE_BOULDER_ALT = FLAT_OTHER + 13;
	static constexpr int FLAT_MINE_BOULDER_ALT_2 = FLAT_OTHER + 14;

	// ---- Raised tiles, lower layer (:228-326) ----------------------------
	static constexpr int RAISED_WALLS = detail::dsXy(1, 6);
	// +1 for open to the right, +2 for open to the left.
	static constexpr int RAISED_WALL = RAISED_WALLS + 0;
	static constexpr int RAISED_WALL_DECO = RAISED_WALLS + 4;
	// Wall that appears behind a top/bottom doorway.
	static constexpr int RAISED_WALL_DOOR = RAISED_WALLS + 8;
	static constexpr int RAISED_WALL_BOOKSHELF = RAISED_WALLS + 12;
	static constexpr int RAISED_WALL_ALT = RAISED_WALLS + 16;
	static constexpr int RAISED_WALL_DECO_ALT = RAISED_WALLS + 20;
	static constexpr int RAISED_WALL_BOOKSHELF_ALT = RAISED_WALLS + 28;

	static constexpr int RAISED_DOORS = detail::dsXy(1, 8);
	static constexpr int RAISED_DOOR = RAISED_DOORS + 0;
	static constexpr int RAISED_DOOR_OPEN = RAISED_DOORS + 1;
	static constexpr int RAISED_DOOR_LOCKED = RAISED_DOORS + 2;
	static constexpr int RAISED_DOOR_CRYSTAL = RAISED_DOORS + 3;
	// Floor tile that appears on a top/bottom doorway.
	static constexpr int RAISED_DOOR_SIDEWAYS = RAISED_DOORS + 4;

	static constexpr int RAISED_OTHER = detail::dsXy(9, 8);
	static constexpr int RAISED_ALCHEMY_POT = RAISED_OTHER + 0;
	static constexpr int RAISED_BARRICADE = RAISED_OTHER + 1;
	static constexpr int RAISED_HIGH_GRASS = RAISED_OTHER + 2;
	static constexpr int RAISED_FURROWED_GRASS = RAISED_OTHER + 3;
	static constexpr int RAISED_HIGH_GRASS_ALT = RAISED_OTHER + 5;
	static constexpr int RAISED_FURROWED_ALT = RAISED_OTHER + 6;
	static constexpr int RAISED_STATUE = RAISED_OTHER + 8;
	static constexpr int RAISED_STATUE_SP = RAISED_OTHER + 9;
	static constexpr int RAISED_REGION_DECO = RAISED_OTHER + 10;
	static constexpr int RAISED_REGION_DECO_ALT = RAISED_OTHER + 11;
	static constexpr int RAISED_MINE_CRYSTAL_BLUE_1 = RAISED_OTHER + 12;
	static constexpr int RAISED_MINE_CRYSTAL_BLUE_2 = RAISED_OTHER + 13;
	static constexpr int RAISED_MINE_CRYSTAL_GREEN_1 = RAISED_OTHER + 14;
	static constexpr int RAISED_MINE_CRYSTAL_GREEN_2 = RAISED_OTHER + 15;
	static constexpr int RAISED_MINE_CRYSTAL_RED_1 = RAISED_OTHER + 16;
	static constexpr int RAISED_MINE_CRYSTAL_RED_2 = RAISED_OTHER + 17;
	static constexpr int RAISED_MINE_BOULDER = RAISED_OTHER + 12;
	static constexpr int RAISED_MINE_BOULDER_ALT = RAISED_OTHER + 13;
	static constexpr int RAISED_MINE_BOULDER_ALT_2 = RAISED_OTHER + 14;

	// ---- Raised tiles, upper layer (:334-412) ----------------------------
	// +1 for open right, +2 for open right-below, +4 for open left-below,
	// +8 for open left.
	static constexpr int WALLS_INTERNAL = detail::dsXy(1, 10);

	// +1 for open to the down-right, +2 for open to the down-left.
	static constexpr int WALLS_OVERHANG = detail::dsXy(1, 13);
	static constexpr int WALL_OVERHANG = WALLS_OVERHANG + 0;
	static constexpr int WALL_OVERHANG_DECO = WALLS_OVERHANG + 4;
	static constexpr int WALL_OVERHANG_WOODEN = WALLS_OVERHANG + 8;
	static constexpr int DOOR_SIDEWAYS_OVERHANG = WALLS_OVERHANG + 16;
	static constexpr int DOOR_SIDEWAYS_OVERHANG_CLOSED = WALLS_OVERHANG + 20;
	static constexpr int DOOR_SIDEWAYS_OVERHANG_LOCKED = WALLS_OVERHANG + 24;
	static constexpr int DOOR_SIDEWAYS_OVERHANG_CRYSTAL = WALLS_OVERHANG + 28;

	static constexpr int DOOR_OVERHANG = detail::dsXy(1, 15);
	static constexpr int DOOR_OVERHANG_OPEN = DOOR_OVERHANG + 1;
	static constexpr int DOOR_OVERHANG_CRYSTAL = DOOR_OVERHANG + 2;
	static constexpr int DOOR_SIDEWAYS = DOOR_OVERHANG + 3;
	static constexpr int DOOR_SIDEWAYS_LOCKED = DOOR_OVERHANG + 4;
	static constexpr int DOOR_SIDEWAYS_CRYSTAL = DOOR_OVERHANG + 5;
	// Exit visuals are rendered flat atm, so they actually underhang.
	static constexpr int EXIT_UNDERHANG = DOOR_OVERHANG + 6;

	static constexpr int OTHER_OVERHANG = detail::dsXy(9, 15);
	static constexpr int ALCHEMY_POT_OVERHANG = OTHER_OVERHANG + 0;
	static constexpr int BARRICADE_OVERHANG = OTHER_OVERHANG + 1;
	static constexpr int HIGH_GRASS_OVERHANG = OTHER_OVERHANG + 2;
	static constexpr int FURROWED_OVERHANG = OTHER_OVERHANG + 3;
	static constexpr int HIGH_GRASS_OVERHANG_ALT = OTHER_OVERHANG + 5;
	static constexpr int FURROWED_OVERHANG_ALT = OTHER_OVERHANG + 6;
	static constexpr int STATUE_OVERHANG = OTHER_OVERHANG + 8;
	static constexpr int STATUE_SP_OVERHANG = OTHER_OVERHANG + 9;
	static constexpr int REGION_DECO_OVERHANG = OTHER_OVERHANG + 10;
	static constexpr int REGION_DECO_ALT_OVERHANG = OTHER_OVERHANG + 11;
	static constexpr int MINE_CRYSTAL_OVERHANG_BLUE = OTHER_OVERHANG + 12;
	static constexpr int MINE_CRYSTAL_OVERHANG_GREEN = OTHER_OVERHANG + 13;
	static constexpr int MINE_CRYSTAL_OVERHANG_RED = OTHER_OVERHANG + 14;
	static constexpr int MINE_BOULDER_OVERHANG = OTHER_OVERHANG + 12;
	static constexpr int MINE_BOULDER_OVERHANG_ALT = OTHER_OVERHANG + 13;
	static constexpr int MINE_BOULDER_OVERHANG_ALT_2 = OTHER_OVERHANG + 14;

	// ---- Level-generation predicates ------------------------------------
	// Java: public static boolean floorTile(int tile) (:178-180)
	static bool floorTile(int tile);

	// Java: public static boolean wallStitcheable(int tile) (:249-254)
	static bool wallStitcheable(int tile);

	// Java: public static boolean doorTile(int tile) (:296-301)
	static bool doorTile(int tile);

	// ---- Direct visuals (:418-471) ---------------------------------------
	// Java exposes these as two mutable SparseArray<Integer> fields filled in
	// a static block and never touched afterwards. The port keeps the exact
	// table content but exposes a lookup, so nothing can mutate it.
	//
	// Java: directVisuals.get(tile, CHASM) -- the lookup with Java's default.
	static int directVisual(int tile);
	// Java: directFlatVisuals.get(tile) -- Java returns an Integer (null when
	// the tile is absent); NULL_TILE (-1) is the port's null, and it is also
	// what DungeonTerrainTilemap's caller would hand to getVisualWithAlts.
	static int directFlatVisual(int tile);

	// ---- Visual selection ------------------------------------------------
	// Java: public static int getRaisedWallTile(int tile, int pos, int right,
	//                                           int below, int left) (:256-271)
	static int getRaisedWallTile(int tile, int pos, int right, int below,
	                             int left);

	// Java: public static int getRaisedDoorTile(int tile, int below) (:282-290)
	static int getRaisedDoorTile(int tile, int below);

	// Java: public static int stitchInternalWallTile(int tile, int right,
	//     int rightBelow, int below, int leftBelow, int left) (:339-352)
	static int stitchInternalWallTile(int tile, int right, int rightBelow,
	                                 int below, int leftBelow, int left);

	// Java: public static int stitchWallOverhangTile(int tile, int rightBelow,
	//                                               int below, int leftBelow)
	// (:365-381)
	static int stitchWallOverhangTile(int tile, int rightBelow, int below,
	                                 int leftBelow);

	// ---- Alternate visuals (:474-554) -------------------------------------
	// Java: public static byte[] tileVariance; (:478). Filled by
	// setupVariance(); public because the Java field is public and tests seed
	// it directly.
	static std::vector<int8_t> tileVariance;

	// Java: public static void setupVariance(int size, long seed) (:480-490)
	static void setupVariance(int size, int64_t seed);

	// Java: public static int getVisualWithAlts(int visual, int pos)
	// (:544-554). Alt priority is back to front, so the lowest chance is
	// applied last (a 67% and a 33% chance work out to 33% each).
	static int getVisualWithAlts(int visual, int pos);

private:
	// Java: private static final int WALL_INTERNAL/WALL_INTERNAL_DECO/
	// WALL_INTERNAL_WOODEN = WALLS_INTERNAL+0/16/32 (:335-337)
	static constexpr int WALL_INTERNAL = WALLS_INTERNAL + 0;
	static constexpr int WALL_INTERNAL_DECO = WALLS_INTERNAL + 16;
	static constexpr int WALL_INTERNAL_WOODEN = WALLS_INTERNAL + 32;
};

}  // namespace tiles
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
