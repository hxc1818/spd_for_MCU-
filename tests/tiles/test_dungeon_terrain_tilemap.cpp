// Tests for the DungeonTerrainTilemap port.
//
// WHAT THIS PINS
//   * the constructor maps Dungeon.level and installs `instance`;
//   * direct floor / decoration visuals go through getVisualWithAlts();
//   * the MiningLevel seam: a level that names itself MiningLevel turns a
//     FLOOR_DECO above a MINE_BOULDER into MINE_FLOOR_DECO_HEAVY;
//   * water stitching (+1 above, +2 right, +4 below, +8 left) and chasm
//     stitching (floor / special floor / wall / water, the REGION_DECO_ALT
//     depth special case, and the `pos > mapWidth` edge);
//   * raised walls (side stitching), doors, statues, region deco, mines,
//     alchemy, barricade and grass;
//   * the flat path, needsRender()'s water skip and the static tile() helper;
//   * RaisedTerrainTilemap: region offsets for grass and doors, flat, and
//     skipCells.
//
// No gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTerrainTilemap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTileSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/RaisedTerrainTilemap.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/Texture.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Dungeon;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::Level;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::Terrain;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::tiles::DungeonTerrainTilemap;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::tiles::DungeonTileSheet;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::tiles::RaisedTerrainTilemap;
using spd::game::com::watabou::noosa::Bitmap;
using spd::game::com::watabou::noosa::Texture;

namespace {

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const char* what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what);
		++g_failures;
	}
}

void checkEqInt(int got, int want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %d, want %d)\n", what, got, want);
		++g_failures;
	}
}

// The smallest concrete Level: Level is abstract (build/createMobs/createItems).
class TestLevel : public Level {
public:
	// The dotted class name the -fno-rtti instanceof checks compare.
	const char* dottedName =
	    "com.shatteredpixel.shatteredpixeldungeon.levels.TestLevelTerrain";

	const char* javaClassName() const override { return dottedName; }
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
};

// Exposes the protected Tilemap grid for the checks.
class ProbeTerrain : public DungeonTerrainTilemap {
public:
	explicit ProbeTerrain(const spd::Ref<Texture>& tex)
	    : DungeonTerrainTilemap(tex) {}

	int dataAt(int pos) const { return data[static_cast<size_t>(pos)]; }
	int gridWidth() const { return mapWidth; }
	int tileCount() const { return size; }
	int visualFor(int pos, int tile, bool flat) {
		return getTileVisual(pos, tile, flat);
	}
	bool needsRenderAt(int pos) { return needsRender(pos); }
};

// Exposes RaisedTerrainTilemap's protected grid the same way.
class ProbeRaised : public RaisedTerrainTilemap {
public:
	explicit ProbeRaised(const spd::Ref<Texture>& tex)
	    : RaisedTerrainTilemap(tex) {}

	int dataAt(int pos) const { return data[static_cast<size_t>(pos)]; }
	int visualFor(int pos, int tile, bool flat) {
		return getTileVisual(pos, tile, flat);
	}
};

void clearMap(TestLevel& level) {
	for (int i = 0; i < level.length(); i++) {
		level.map[static_cast<size_t>(i)] = Terrain::EMPTY;
	}
}

void remap(ProbeTerrain& terrain, const TestLevel& level) {
	const std::vector<int> cells(level.map.begin(), level.map.end());
	terrain.map(cells, level.width());
}

void remapRaised(ProbeRaised& raised, const TestLevel& level) {
	const std::vector<int> cells(level.map.begin(), level.map.end());
	raised.map(cells, level.width());
}

}  // namespace

int main() {
	const spd::Ref<Level> oldLevel = Dungeon::level;
	const int32_t oldDepth = Dungeon::depth;
	const int32_t oldBranch = Dungeon::branch;
	const std::vector<int8_t> oldVariance = DungeonTileSheet::tileVariance;
	DungeonTerrainTilemap* const oldInstance = DungeonTerrainTilemap::instance;

	auto level = spd::makeRef<TestLevel>();
	level->setSize(7, 7);  // also initialises PathFinder's offsets
	clearMap(*level);
	Dungeon::level = level;
	Dungeon::depth = 1;
	Dungeon::branch = 0;
	DungeonTileSheet::tileVariance.assign(100, 99);

	// 128x128 gives the film 64 frames, enough for every FLAT_* id tested.
	auto tileBmp = spd::makeRef<Bitmap>(128, 128, 0xFFFFFFFFu);
	auto tileTex = spd::makeRef<Texture>(tileBmp);

	{
		ProbeTerrain terrain(tileTex);
		check(DungeonTerrainTilemap::instance == &terrain,
		      "ctor installs instance");
		checkEqInt(terrain.gridWidth(), 7, "ctor maps the level width");
		checkEqInt(terrain.tileCount(), 49, "ctor maps every level cell");

		// --------------------------------------------------- direct visuals
		level->map[24] = Terrain::EMPTY;
		remap(terrain, *level);
		checkEqInt(terrain.dataAt(24), DungeonTileSheet::FLOOR,
		           "floor: EMPTY is FLOOR");
		level->map[24] = Terrain::GRASS;
		remap(terrain, *level);
		checkEqInt(terrain.dataAt(24), DungeonTileSheet::GRASS,
		           "floor: GRASS");
		level->map[24] = Terrain::EMPTY_DECO;
		remap(terrain, *level);
		checkEqInt(terrain.dataAt(24), DungeonTileSheet::FLOOR_DECO,
		           "floor: EMPTY_DECO");

		// -------------------------------------------------- MiningLevel seam
		level->dottedName =
		    "com.shatteredpixel.shatteredpixeldungeon.levels.MiningLevel";
		clearMap(*level);
		level->map[24] = Terrain::EMPTY_DECO;
		remap(terrain, *level);
		checkEqInt(terrain.dataAt(24), DungeonTileSheet::FLOOR_DECO,
		           "mining: floor deco without a boulder");
		level->map[17] = Terrain::MINE_BOULDER;  // NEIGHBOURS4[0] = -width
		remap(terrain, *level);
		checkEqInt(terrain.dataAt(24), DungeonTileSheet::MINE_FLOOR_DECO_HEAVY,
		           "mining: a boulder neighbour makes the heavy deco");
		level->dottedName =
		    "com.shatteredpixel.shatteredpixeldungeon.levels.TestLevelTerrain";
		remap(terrain, *level);
		checkEqInt(terrain.dataAt(24), DungeonTileSheet::FLOOR_DECO,
		           "non-mining: the boulder is ignored");

		// ------------------------------------------------------- raised wall
		clearMap(*level);
		level->map[24] = Terrain::WALL;
		remap(terrain, *level);
		checkEqInt(terrain.dataAt(24), DungeonTileSheet::RAISED_WALL + 3,
		           "wall: raised, both sides open");
		level->map[23] = Terrain::WALL;
		remap(terrain, *level);
		checkEqInt(terrain.dataAt(24), DungeonTileSheet::RAISED_WALL + 1,
		           "wall: a left wall closes its +2");
		level->map[25] = Terrain::WALL;
		remap(terrain, *level);
		checkEqInt(terrain.dataAt(24), DungeonTileSheet::RAISED_WALL,
		           "wall: both neighbours closed");
		// A wall above nothing at the bottom row has no below cell.
		clearMap(*level);
		level->map[45] = Terrain::WALL;  // row 6
		remap(terrain, *level);
		checkEqInt(terrain.dataAt(45), -1,
		           "wall: no below cell means no raised wall");
		checkEqInt(terrain.visualFor(24, Terrain::WALL, true),
		           DungeonTileSheet::FLAT_WALL, "wall: flat visual");

		// ------------------------------------------------------------ water
		clearMap(*level);
		level->map[24] = Terrain::WATER;
		remap(terrain, *level);
		checkEqInt(terrain.dataAt(24), DungeonTileSheet::WATER + 15,
		           "water: four stitcheable neighbours");
		level->map[17] = Terrain::WALL;  // top
		remap(terrain, *level);
		checkEqInt(terrain.dataAt(24), DungeonTileSheet::WATER + 14,
		           "water: top bit 1 drops");
		level->map[17] = Terrain::EMPTY;
		level->map[25] = Terrain::WALL;  // right
		remap(terrain, *level);
		checkEqInt(terrain.dataAt(24), DungeonTileSheet::WATER + 13,
		           "water: right bit 2 drops");
		level->map[31] = Terrain::WALL;  // bottom
		remap(terrain, *level);
		checkEqInt(terrain.dataAt(24), DungeonTileSheet::WATER + 9,
		           "water: bottom bit 4 drops");
		level->map[23] = Terrain::WALL;  // left
		level->map[17] = Terrain::WALL;  // top again
		remap(terrain, *level);
		checkEqInt(terrain.dataAt(24), DungeonTileSheet::WATER,
		           "water: no stitcheable neighbour");
		// Water is stitched before the flat test, so flat does not skip it.
		level->map[25] = Terrain::EMPTY;
		remap(terrain, *level);
		checkEqInt(terrain.visualFor(24, Terrain::WATER, true),
		           DungeonTileSheet::WATER + 2,
		           "water: flat still stitches");

		// ------------------------------------------------------------ chasm
		clearMap(*level);
		level->map[24] = Terrain::CHASM;
		remap(terrain, *level);
		checkEqInt(terrain.dataAt(24), DungeonTileSheet::CHASM_FLOOR,
		           "chasm: above EMPTY is CHASM_FLOOR");
		level->map[17] = Terrain::WALL;
		remap(terrain, *level);
		checkEqInt(terrain.dataAt(24), DungeonTileSheet::CHASM_WALL,
		           "chasm: above WALL is CHASM_WALL");
		level->map[17] = Terrain::WATER;
		remap(terrain, *level);
		checkEqInt(terrain.dataAt(24), DungeonTileSheet::CHASM_WATER,
		           "chasm: above WATER is CHASM_WATER");
		level->map[17] = Terrain::EMPTY_SP;
		remap(terrain, *level);
		checkEqInt(terrain.dataAt(24), DungeonTileSheet::CHASM_FLOOR_SP,
		           "chasm: above EMPTY_SP is CHASM_FLOOR_SP");
		level->map[17] = Terrain::STATUE_SP;
		remap(terrain, *level);
		checkEqInt(terrain.dataAt(24), DungeonTileSheet::CHASM_FLOOR_SP,
		           "chasm: above STATUE_SP is CHASM_FLOOR_SP");
		level->map[17] = Terrain::CRYSTAL_DOOR;
		remap(terrain, *level);
		checkEqInt(terrain.dataAt(24), DungeonTileSheet::CHASM,
		           "chasm: an unlisted tile is plain CHASM");

		// REGION_DECO_ALT is the depth-dependent special case.
		level->map[17] = Terrain::REGION_DECO_ALT;
		Dungeon::depth = 1;
		remap(terrain, *level);
		checkEqInt(terrain.dataAt(24), DungeonTileSheet::CHASM_FLOOR_SP,
		           "chasm: alt region deco, depth 1");
		Dungeon::depth = 6;
		remap(terrain, *level);
		checkEqInt(terrain.dataAt(24), DungeonTileSheet::CHASM,
		           "chasm: alt region deco, depth 6");
		Dungeon::depth = 15;
		remap(terrain, *level);
		checkEqInt(terrain.dataAt(24), DungeonTileSheet::CHASM_FLOOR_SP,
		           "chasm: alt region deco, depth 15");
		Dungeon::depth = 21;
		remap(terrain, *level);
		checkEqInt(terrain.dataAt(24), DungeonTileSheet::CHASM_FLOOR,
		           "chasm: alt region deco, depth 21");
		Dungeon::depth = 1;

		// Java reads the cell above only when pos > mapWidth (strict).
		clearMap(*level);
		level->map[0] = Terrain::WALL;
		remap(terrain, *level);
		checkEqInt(terrain.visualFor(7, Terrain::CHASM, false),
		           DungeonTileSheet::CHASM,
		           "chasm: pos == mapWidth does not read above");

		// ------------------------------------------------------------- door
		clearMap(*level);
		level->map[24] = Terrain::DOOR;
		remap(terrain, *level);
		checkEqInt(terrain.dataAt(24), DungeonTileSheet::RAISED_DOOR,
		           "door: raised");
		// Java passes map[pos - mapWidth], the cell ABOVE, as
		// getRaisedDoorTile's `below`, so a wall above makes the door sideways.
		level->map[17] = Terrain::WALL;
		remap(terrain, *level);
		checkEqInt(terrain.dataAt(24), DungeonTileSheet::RAISED_DOOR_SIDEWAYS,
		           "door: a wall above is sideways");
		level->map[17] = Terrain::EMPTY;
		level->map[24] = Terrain::OPEN_DOOR;
		remap(terrain, *level);
		checkEqInt(terrain.dataAt(24), DungeonTileSheet::RAISED_DOOR_OPEN,
		           "door: open");
		level->map[24] = Terrain::LOCKED_DOOR;
		remap(terrain, *level);
		checkEqInt(terrain.dataAt(24), DungeonTileSheet::RAISED_DOOR_LOCKED,
		           "door: locked");
		level->map[24] = Terrain::HERO_LKD_DR;
		remap(terrain, *level);
		checkEqInt(terrain.dataAt(24), DungeonTileSheet::RAISED_DOOR_LOCKED,
		           "door: hero-locked");
		level->map[24] = Terrain::CRYSTAL_DOOR;
		remap(terrain, *level);
		checkEqInt(terrain.dataAt(24), DungeonTileSheet::RAISED_DOOR_CRYSTAL,
		           "door: crystal");

		// ------------------------------------- the remaining raised visuals
		struct RaisedCase {
			int terrain;
			int visual;
			const char* what;
		};
		const RaisedCase raised[] = {
		    {Terrain::STATUE, DungeonTileSheet::RAISED_STATUE, "statue"},
		    {Terrain::STATUE_SP, DungeonTileSheet::RAISED_STATUE_SP,
		     "special statue"},
		    {Terrain::REGION_DECO, DungeonTileSheet::RAISED_REGION_DECO,
		     "region deco"},
		    {Terrain::REGION_DECO_ALT, DungeonTileSheet::RAISED_REGION_DECO_ALT,
		     "alt region deco"},
		    {Terrain::MINE_CRYSTAL, DungeonTileSheet::RAISED_MINE_CRYSTAL_BLUE_1,
		     "mine crystal"},
		    {Terrain::MINE_BOULDER, DungeonTileSheet::RAISED_MINE_BOULDER,
		     "mine boulder"},
		    {Terrain::ALCHEMY, DungeonTileSheet::RAISED_ALCHEMY_POT,
		     "alchemy pot"},
		    {Terrain::BARRICADE, DungeonTileSheet::RAISED_BARRICADE,
		     "barricade"},
		    {Terrain::HIGH_GRASS, DungeonTileSheet::RAISED_HIGH_GRASS,
		     "high grass"},
		    {Terrain::FURROWED_GRASS, DungeonTileSheet::RAISED_FURROWED_GRASS,
		     "furrowed grass"},
		};
		for (const RaisedCase& c : raised) {
			clearMap(*level);
			level->map[24] = c.terrain;
			remap(terrain, *level);
			checkEqInt(terrain.dataAt(24), c.visual, c.what);
		}

		// Variance picks the alt grass visuals.
		DungeonTileSheet::tileVariance.assign(100, 0);
		clearMap(*level);
		level->map[24] = Terrain::HIGH_GRASS;
		remap(terrain, *level);
		checkEqInt(terrain.dataAt(24), DungeonTileSheet::RAISED_HIGH_GRASS_ALT,
		           "high grass: variance picks the alt");
		level->map[24] = Terrain::FURROWED_GRASS;
		remap(terrain, *level);
		checkEqInt(terrain.dataAt(24),
		           DungeonTileSheet::RAISED_FURROWED_ALT,
		           "furrowed grass: variance picks the alt");
		DungeonTileSheet::tileVariance.assign(100, 99);

		// The final else: a tile no table knows draws nothing.
		checkEqInt(terrain.visualFor(24, 99, false),
		           DungeonTileSheet::NULL_TILE,
		           "unknown tile: nothing raised");

		// -------------------------------------------------------- flat path
		checkEqInt(terrain.visualFor(24, Terrain::WALL, true),
		           DungeonTileSheet::FLAT_WALL, "flat: WALL");
		checkEqInt(terrain.visualFor(24, Terrain::DOOR, true),
		           DungeonTileSheet::FLAT_DOOR, "flat: DOOR");
		checkEqInt(terrain.visualFor(24, 99, true), -1,
		           "flat: no entry draws nothing (Java NPEs)");

		// ------------------------------------------------------ needsRender
		clearMap(*level);
		level->map[24] = Terrain::WATER;
		remap(terrain, *level);
		check(terrain.needsRenderAt(24),
		      "needsRender: stitched water still renders");
		level->map[17] = Terrain::WALL;
		level->map[25] = Terrain::WALL;
		level->map[31] = Terrain::WALL;
		level->map[23] = Terrain::WALL;
		remap(terrain, *level);
		checkEqInt(terrain.dataAt(24), DungeonTileSheet::WATER,
		           "needsRender: bare water visual");
		check(!terrain.needsRenderAt(24),
		      "needsRender: the bare water visual is skipped");
		level->map[24] = Terrain::EMPTY;
		remap(terrain, *level);
		check(terrain.needsRenderAt(24), "needsRender: a floor renders");

		// ----------------------------------------------------- static tile()
		clearMap(*level);
		level->map[24] = Terrain::WALL;
		remap(terrain, *level);
		const spd::Ref<spd::game::com::watabou::noosa::Image> img =
		    DungeonTerrainTilemap::tile(24, Terrain::WALL);
		check(img != nullptr, "tile(): returns an image");
		check(img != nullptr && img->texture == tileTex,
		      "tile(): uses the instance texture");
		check(img != nullptr && img->frame().width() > 0.0f,
		      "tile(): frames the flat wall");
	}

	// ================================================================ part 2
	// RaisedTerrainTilemap: region blocks and skipCells.
	{
		Dungeon::depth = 1;  // region 0, offset 0
		DungeonTileSheet::tileVariance.assign(100, 99);
		RaisedTerrainTilemap::skipCells.add(1234);
		ProbeRaised raised(tileTex);
		check(RaisedTerrainTilemap::skipCells.isEmpty(),
		      "raised ctor clears skipCells");

		clearMap(*level);
		level->map[24] = Terrain::HIGH_GRASS;
		remapRaised(raised, *level);
		checkEqInt(raised.dataAt(24), 0,
		           "raised: high grass is regionOffset (0)");
		DungeonTileSheet::tileVariance.assign(100, 0);
		remapRaised(raised, *level);
		checkEqInt(raised.dataAt(24), 2,
		           "raised: high grass alt is regionOffset+2");

		DungeonTileSheet::tileVariance.assign(100, 99);
		level->map[24] = Terrain::FURROWED_GRASS;
		remapRaised(raised, *level);
		checkEqInt(raised.dataAt(24), 1,
		           "raised: furrowed grass is regionOffset+1");
		DungeonTileSheet::tileVariance.assign(100, 0);
		remapRaised(raised, *level);
		checkEqInt(raised.dataAt(24), 3,
		           "raised: furrowed grass alt is regionOffset+1+2");

		// A door with walls on both sides is the doorway block.
		DungeonTileSheet::tileVariance.assign(100, 99);
		clearMap(*level);
		level->map[24] = Terrain::DOOR;
		level->map[23] = Terrain::WALL;
		level->map[25] = Terrain::WALL;
		remapRaised(raised, *level);
		checkEqInt(raised.dataAt(24), 4,
		           "raised: flanked door is regionOffset+4");
		level->map[23] = Terrain::EMPTY;
		remapRaised(raised, *level);
		checkEqInt(raised.dataAt(24), -1,
		           "raised: an unflanked door draws nothing");

		// depth 6: region = (6-1)/5 = 1, offset 8.
		Dungeon::depth = 6;
		clearMap(*level);
		level->map[24] = Terrain::HIGH_GRASS;
		remapRaised(raised, *level);
		checkEqInt(raised.dataAt(24), 8,
		           "raised: region 1 shifts high grass by 8");
		level->map[24] = Terrain::FURROWED_GRASS;
		remapRaised(raised, *level);
		checkEqInt(raised.dataAt(24), 9,
		           "raised: region 1 shifts furrowed grass by 8");
		Dungeon::depth = 1;

		// flat and skipCells both suppress the cell.
		checkEqInt(raised.visualFor(24, Terrain::HIGH_GRASS, true), -1,
		           "raised: flat returns -1");
		RaisedTerrainTilemap::skipCells.add(24);
		checkEqInt(raised.visualFor(24, Terrain::HIGH_GRASS, false), -1,
		           "raised: skipCells suppresses");
		RaisedTerrainTilemap::skipCells.remove(24);
		checkEqInt(raised.visualFor(24, Terrain::EMPTY, false), -1,
		           "raised: a floor has no raised visual");
	}

	DungeonTerrainTilemap::instance = oldInstance;
	Dungeon::level = oldLevel;
	Dungeon::depth = oldDepth;
	Dungeon::branch = oldBranch;
	DungeonTileSheet::tileVariance = oldVariance;

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("dungeon_terrain_tilemap: all %d checks passed\n", g_checks);
	return 0;
}
