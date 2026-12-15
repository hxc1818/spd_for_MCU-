// Tests for the DungeonWallsTilemap port and the DungeonTileSheet visual API
// it consumes.
//
// WHAT THIS PINS
//  1. DungeonTileSheet: exact ids for the wall/door/overhang constants,
//     doorTile(), getRaisedDoorTile(), getRaisedWallTile(), the four stitch
//     bits of stitchInternalWallTile(), the two of stitchWallOverhangTile(),
//     the directVisuals/directFlatVisuals table content, getVisualWithAlts()
//     and setupVariance() determinism.
//  2. DungeonWallsTilemap: the constructor maps Dungeon.level and clears
//     skipCells; a wall stitches its four diagonal neighbours in the right
//     slots; a wall above a door is a sideways door face, above an open door
//     nothing; exits underhang; a floor above a wall is an overhang; door /
//     statue / region deco / mine / grass overhangs pick the right visual;
//     skipCells suppresses a cell; flat always returns -1; overlapsPoint and
//     overlapsScreenPoint are always true.
//
// No gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTileSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonWallsTilemap.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Texture.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Dungeon;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::Level;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::Terrain;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::tiles::DungeonTileSheet;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::tiles::DungeonWallsTilemap;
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
	const char* javaClassName() const override {
		return "com.shatteredpixel.shatteredpixeldungeon.levels.TestLevelWalls";
	}
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
};

// Exposes the protected Tilemap grid for the checks.
class ProbeWalls : public DungeonWallsTilemap {
public:
	explicit ProbeWalls(const spd::Ref<Texture>& tex) : DungeonWallsTilemap(tex) {}

	int dataAt(int pos) const { return data[static_cast<size_t>(pos)]; }
	int gridWidth() const { return mapWidth; }
	int tileCount() const { return size; }
	int visualFor(int pos, int tile, bool flat) {
		return getTileVisual(pos, tile, flat);
	}
};

void clearMap(TestLevel& level) {
	for (int i = 0; i < level.length(); i++) {
		level.map[static_cast<size_t>(i)] = Terrain::EMPTY;
	}
}

void remap(ProbeWalls& walls, const TestLevel& level) {
	const std::vector<int> cells(level.map.begin(), level.map.end());
	walls.map(cells, level.width());
}

}  // namespace

int main() {
	// ================================================================ part 1
	// DungeonTileSheet: the visual-selection half.
	{
		// Exact ids from xy(x,y) = (x-1) + 16*(y-1): a transcription check.
		checkEqInt(DungeonTileSheet::FLAT_WALL, 48, "FLAT_WALL id");
		checkEqInt(DungeonTileSheet::RAISED_WALL, 80, "RAISED_WALL id");
		checkEqInt(DungeonTileSheet::WALL_OVERHANG, 192, "WALL_OVERHANG id");
		checkEqInt(DungeonTileSheet::DOOR_SIDEWAYS_OVERHANG, 208,
		           "DOOR_SIDEWAYS_OVERHANG id");
		checkEqInt(DungeonTileSheet::DOOR_OVERHANG, 224, "DOOR_OVERHANG id");
		checkEqInt(DungeonTileSheet::DOOR_SIDEWAYS, 227, "DOOR_SIDEWAYS id");
		checkEqInt(DungeonTileSheet::EXIT_UNDERHANG, 230, "EXIT_UNDERHANG id");

		// doorTile(): the five door terrains, and SECRET_DOOR is not one.
		check(DungeonTileSheet::doorTile(Terrain::DOOR), "DOOR is a door");
		check(DungeonTileSheet::doorTile(Terrain::LOCKED_DOOR),
		      "LOCKED_DOOR is a door");
		check(DungeonTileSheet::doorTile(Terrain::HERO_LKD_DR),
		      "HERO_LKD_DR is a door");
		check(DungeonTileSheet::doorTile(Terrain::CRYSTAL_DOOR),
		      "CRYSTAL_DOOR is a door");
		check(DungeonTileSheet::doorTile(Terrain::OPEN_DOOR),
		      "OPEN_DOOR is a door");
		check(!DungeonTileSheet::doorTile(Terrain::SECRET_DOOR),
		      "SECRET_DOOR is not in doorTiles");
		check(!DungeonTileSheet::doorTile(Terrain::WALL), "WALL is not a door");
		check(!DungeonTileSheet::doorTile(DungeonTileSheet::NULL_TILE),
		      "NULL_TILE is not a door");

		// getRaisedDoorTile(): a stitcheable below wins, then the door kind.
		checkEqInt(DungeonTileSheet::getRaisedDoorTile(Terrain::DOOR,
		                                               Terrain::WALL),
		           DungeonTileSheet::RAISED_DOOR_SIDEWAYS,
		           "raised door: wall below is sideways");
		checkEqInt(DungeonTileSheet::getRaisedDoorTile(Terrain::WALL,
		                                               Terrain::LOCKED_EXIT),
		           DungeonTileSheet::RAISED_DOOR_SIDEWAYS,
		           "raised door: locked exit below is sideways");
		checkEqInt(DungeonTileSheet::getRaisedDoorTile(Terrain::DOOR,
		                                               Terrain::EMPTY),
		           DungeonTileSheet::RAISED_DOOR, "raised door: closed");
		checkEqInt(DungeonTileSheet::getRaisedDoorTile(Terrain::OPEN_DOOR,
		                                               Terrain::EMPTY),
		           DungeonTileSheet::RAISED_DOOR_OPEN, "raised door: open");
		checkEqInt(DungeonTileSheet::getRaisedDoorTile(Terrain::LOCKED_DOOR,
		                                               Terrain::EMPTY),
		           DungeonTileSheet::RAISED_DOOR_LOCKED,
		           "raised door: locked");
		checkEqInt(DungeonTileSheet::getRaisedDoorTile(Terrain::HERO_LKD_DR,
		                                               Terrain::EMPTY),
		           DungeonTileSheet::RAISED_DOOR_LOCKED,
		           "raised door: hero-locked uses the locked visual");

		// getRaisedWallTile(): -1 above nothing/stitcheable, else the wall kind
		// plus right/left stitching, through getVisualWithAlts.
		const std::vector<int8_t> savedVariance = DungeonTileSheet::tileVariance;
		DungeonTileSheet::tileVariance.assign(100, 99);

		checkEqInt(DungeonTileSheet::getRaisedWallTile(
		               Terrain::WALL, 0, Terrain::WALL, -1, Terrain::WALL),
		           -1, "raised wall: no below");
		checkEqInt(DungeonTileSheet::getRaisedWallTile(
		               Terrain::WALL, 0, Terrain::WALL, Terrain::WALL,
		               Terrain::WALL),
		           -1, "raised wall: wall below");
		checkEqInt(DungeonTileSheet::getRaisedWallTile(
		               Terrain::WALL, 0, Terrain::WALL, Terrain::DOOR,
		               Terrain::WALL),
		           DungeonTileSheet::RAISED_WALL_DOOR,
		           "raised wall: door below");
		checkEqInt(DungeonTileSheet::getRaisedWallTile(
		               Terrain::WALL, 0, Terrain::WALL, Terrain::EMPTY,
		               Terrain::WALL),
		           DungeonTileSheet::RAISED_WALL, "raised wall: plain");
		checkEqInt(DungeonTileSheet::getRaisedWallTile(
		               Terrain::WALL, 0, Terrain::EMPTY, Terrain::EMPTY,
		               Terrain::WALL),
		           DungeonTileSheet::RAISED_WALL + 1,
		           "raised wall: open right adds 1");
		checkEqInt(DungeonTileSheet::getRaisedWallTile(
		               Terrain::WALL, 0, Terrain::WALL, Terrain::EMPTY,
		               Terrain::EMPTY),
		           DungeonTileSheet::RAISED_WALL + 2,
		           "raised wall: open left adds 2");
		checkEqInt(DungeonTileSheet::getRaisedWallTile(
		               Terrain::WALL_DECO, 0, Terrain::WALL, Terrain::EMPTY,
		               Terrain::WALL),
		           DungeonTileSheet::RAISED_WALL_DECO,
		           "raised wall: deco");
		checkEqInt(DungeonTileSheet::getRaisedWallTile(
		               Terrain::BOOKSHELF, 0, Terrain::WALL, Terrain::EMPTY,
		               Terrain::WALL),
		           DungeonTileSheet::RAISED_WALL_BOOKSHELF,
		           "raised wall: bookshelf");
		checkEqInt(DungeonTileSheet::getRaisedWallTile(
		               Terrain::SECRET_DOOR, 0, Terrain::WALL, Terrain::EMPTY,
		               Terrain::WALL),
		           DungeonTileSheet::RAISED_WALL,
		           "raised wall: secret door looks like a wall");
		checkEqInt(DungeonTileSheet::getRaisedWallTile(
		               Terrain::EMPTY, 0, Terrain::WALL, Terrain::EMPTY,
		               Terrain::WALL),
		           -1, "raised wall: not a wall terrain");

		// An alternate visual when the variance rolls below the chance.
		DungeonTileSheet::tileVariance[0] = 0;
		checkEqInt(DungeonTileSheet::getRaisedWallTile(
		               Terrain::WALL, 0, Terrain::WALL, Terrain::EMPTY,
		               Terrain::WALL),
		           DungeonTileSheet::RAISED_WALL_ALT,
		           "raised wall: variance picks the alt");
		DungeonTileSheet::tileVariance = savedVariance;
	}

	// ================================================================ part 2
	// stitchInternalWallTile / stitchWallOverhangTile stitch bits.
	{
		// All four neighbours stitched: the base visual.
		const int internalBase = DungeonTileSheet::stitchInternalWallTile(
		    Terrain::WALL, Terrain::WALL, Terrain::WALL, Terrain::WALL,
		    Terrain::WALL, Terrain::WALL);

		checkEqInt(DungeonTileSheet::stitchInternalWallTile(
		               Terrain::WALL, Terrain::EMPTY, Terrain::WALL,
		               Terrain::WALL, Terrain::WALL, Terrain::WALL),
		           internalBase + 1, "internal wall: open right adds 1");
		checkEqInt(DungeonTileSheet::stitchInternalWallTile(
		               Terrain::WALL, Terrain::WALL, Terrain::EMPTY,
		               Terrain::WALL, Terrain::WALL, Terrain::WALL),
		           internalBase + 2, "internal wall: open right-below adds 2");
		checkEqInt(DungeonTileSheet::stitchInternalWallTile(
		               Terrain::WALL, Terrain::WALL, Terrain::WALL,
		               Terrain::WALL, Terrain::EMPTY, Terrain::WALL),
		           internalBase + 4, "internal wall: open left-below adds 4");
		checkEqInt(DungeonTileSheet::stitchInternalWallTile(
		               Terrain::WALL, Terrain::WALL, Terrain::WALL,
		               Terrain::WALL, Terrain::WALL, Terrain::EMPTY),
		           internalBase + 8, "internal wall: open left adds 8");

		// Bookshelf (own tile or below) uses the wooden variant.
		const int wooden = DungeonTileSheet::stitchInternalWallTile(
		    Terrain::BOOKSHELF, Terrain::WALL, Terrain::WALL, Terrain::WALL,
		    Terrain::WALL, Terrain::WALL);
		check(wooden != internalBase, "internal wall: bookshelf is wooden");
		checkEqInt(DungeonTileSheet::stitchInternalWallTile(
		               Terrain::WALL, Terrain::WALL, Terrain::WALL,
		               Terrain::BOOKSHELF, Terrain::WALL, Terrain::WALL),
		           wooden, "internal wall: bookshelf below is wooden");

		// Dungeon.branch == 1 gives WALL_DECO its own variant.
		const int32_t savedBranch = Dungeon::branch;
		Dungeon::branch = 0;
		const int decoBranch0 = DungeonTileSheet::stitchInternalWallTile(
		    Terrain::WALL_DECO, Terrain::WALL, Terrain::WALL, Terrain::WALL,
		    Terrain::WALL, Terrain::WALL);
		Dungeon::branch = 1;
		const int decoBranch1 = DungeonTileSheet::stitchInternalWallTile(
		    Terrain::WALL_DECO, Terrain::WALL, Terrain::WALL, Terrain::WALL,
		    Terrain::WALL, Terrain::WALL);
		check(decoBranch0 != decoBranch1,
		      "internal wall: branch 1 changes the WALL_DECO visual");
		Dungeon::branch = savedBranch;

		// Overhang: base plus open down-right (+1) / down-left (+2).
		const int overhangBase = DungeonTileSheet::stitchWallOverhangTile(
		    Terrain::EMPTY, Terrain::WALL, Terrain::WALL, Terrain::WALL);
		checkEqInt(overhangBase, DungeonTileSheet::WALL_OVERHANG,
		           "overhang: plain wall base");
		checkEqInt(DungeonTileSheet::stitchWallOverhangTile(
		               Terrain::EMPTY, Terrain::EMPTY, Terrain::WALL,
		               Terrain::WALL),
		           overhangBase + 1, "overhang: open right-below adds 1");
		checkEqInt(DungeonTileSheet::stitchWallOverhangTile(
		               Terrain::EMPTY, Terrain::WALL, Terrain::WALL,
		               Terrain::EMPTY),
		           overhangBase + 2, "overhang: open left-below adds 2");

		checkEqInt(DungeonTileSheet::stitchWallOverhangTile(
		               Terrain::OPEN_DOOR, Terrain::WALL, Terrain::WALL,
		               Terrain::WALL),
		           DungeonTileSheet::DOOR_SIDEWAYS_OVERHANG,
		           "overhang: open door");
		checkEqInt(DungeonTileSheet::stitchWallOverhangTile(
		               Terrain::DOOR, Terrain::WALL, Terrain::WALL,
		               Terrain::WALL),
		           DungeonTileSheet::DOOR_SIDEWAYS_OVERHANG_CLOSED,
		           "overhang: closed door");
		checkEqInt(DungeonTileSheet::stitchWallOverhangTile(
		               Terrain::LOCKED_DOOR, Terrain::WALL, Terrain::WALL,
		               Terrain::WALL),
		           DungeonTileSheet::DOOR_SIDEWAYS_OVERHANG_LOCKED,
		           "overhang: locked door");
		checkEqInt(DungeonTileSheet::stitchWallOverhangTile(
		               Terrain::HERO_LKD_DR, Terrain::WALL, Terrain::WALL,
		               Terrain::WALL),
		           DungeonTileSheet::DOOR_SIDEWAYS_OVERHANG_LOCKED,
		           "overhang: hero-locked door");
		checkEqInt(DungeonTileSheet::stitchWallOverhangTile(
		               Terrain::CRYSTAL_DOOR, Terrain::WALL, Terrain::WALL,
		               Terrain::WALL),
		           DungeonTileSheet::DOOR_SIDEWAYS_OVERHANG_CRYSTAL,
		           "overhang: crystal door");
		checkEqInt(DungeonTileSheet::stitchWallOverhangTile(
		               Terrain::EMPTY, Terrain::WALL, Terrain::BOOKSHELF,
		               Terrain::WALL),
		           DungeonTileSheet::WALL_OVERHANG_WOODEN,
		           "overhang: bookshelf below is wooden");

		const int32_t savedBranch2 = Dungeon::branch;
		Dungeon::branch = 0;
		checkEqInt(DungeonTileSheet::stitchWallOverhangTile(
		               Terrain::EMPTY, Terrain::WALL, Terrain::WALL_DECO,
		               Terrain::WALL),
		           DungeonTileSheet::WALL_OVERHANG,
		           "overhang: deco below is plain outside branch 1");
		Dungeon::branch = 1;
		checkEqInt(DungeonTileSheet::stitchWallOverhangTile(
		               Terrain::EMPTY, Terrain::WALL, Terrain::WALL_DECO,
		               Terrain::WALL),
		           DungeonTileSheet::WALL_OVERHANG_DECO,
		           "overhang: branch 1 gives WALL_DECO its own visual");
		Dungeon::branch = savedBranch2;
	}

	// ================================================================ part 3
	// directVisuals / directFlatVisuals.
	{
		checkEqInt(DungeonTileSheet::directVisual(Terrain::EMPTY),
		           DungeonTileSheet::FLOOR, "direct: EMPTY is FLOOR");
		checkEqInt(DungeonTileSheet::directVisual(Terrain::GRASS),
		           DungeonTileSheet::GRASS, "direct: GRASS");
		checkEqInt(DungeonTileSheet::directVisual(Terrain::EMPTY_WELL),
		           DungeonTileSheet::EMPTY_WELL, "direct: EMPTY_WELL");
		checkEqInt(DungeonTileSheet::directVisual(Terrain::ENTRANCE),
		           DungeonTileSheet::ENTRANCE, "direct: ENTRANCE");
		checkEqInt(DungeonTileSheet::directVisual(Terrain::EXIT),
		           DungeonTileSheet::EXIT, "direct: EXIT");
		checkEqInt(DungeonTileSheet::directVisual(Terrain::EMBERS),
		           DungeonTileSheet::EMBERS, "direct: EMBERS");
		checkEqInt(DungeonTileSheet::directVisual(Terrain::PEDESTAL),
		           DungeonTileSheet::PEDESTAL, "direct: PEDESTAL");
		checkEqInt(DungeonTileSheet::directVisual(Terrain::EMPTY_SP),
		           DungeonTileSheet::FLOOR_SP, "direct: EMPTY_SP");
		checkEqInt(DungeonTileSheet::directVisual(Terrain::ENTRANCE_SP),
		           DungeonTileSheet::ENTRANCE_SP, "direct: ENTRANCE_SP");
		checkEqInt(DungeonTileSheet::directVisual(Terrain::SECRET_TRAP),
		           DungeonTileSheet::FLOOR, "direct: SECRET_TRAP is FLOOR");
		checkEqInt(DungeonTileSheet::directVisual(Terrain::TRAP),
		           DungeonTileSheet::FLOOR, "direct: TRAP is FLOOR");
		checkEqInt(DungeonTileSheet::directVisual(Terrain::INACTIVE_TRAP),
		           DungeonTileSheet::FLOOR, "direct: INACTIVE_TRAP is FLOOR");
		checkEqInt(DungeonTileSheet::directVisual(Terrain::CUSTOM_DECO),
		           DungeonTileSheet::FLOOR, "direct: CUSTOM_DECO is FLOOR");
		checkEqInt(DungeonTileSheet::directVisual(Terrain::CUSTOM_DECO_EMPTY),
		           DungeonTileSheet::FLOOR,
		           "direct: CUSTOM_DECO_EMPTY is FLOOR");
		checkEqInt(DungeonTileSheet::directVisual(Terrain::CUSTOM_DECO_WTR),
		           DungeonTileSheet::WATER, "direct: CUSTOM_DECO_WTR is WATER");
		checkEqInt(DungeonTileSheet::directVisual(Terrain::EMPTY_DECO),
		           DungeonTileSheet::FLOOR_DECO, "direct: EMPTY_DECO");
		checkEqInt(DungeonTileSheet::directVisual(Terrain::LOCKED_EXIT),
		           DungeonTileSheet::LOCKED_EXIT, "direct: LOCKED_EXIT");
		checkEqInt(DungeonTileSheet::directVisual(Terrain::UNLOCKED_EXIT),
		           DungeonTileSheet::UNLOCKED_EXIT, "direct: UNLOCKED_EXIT");
		checkEqInt(DungeonTileSheet::directVisual(Terrain::WELL),
		           DungeonTileSheet::WELL, "direct: WELL");
		checkEqInt(DungeonTileSheet::directVisual(Terrain::WALL),
		           DungeonTileSheet::CHASM, "direct: WALL takes the CHASM default");

		// floorTile() agrees with the table (the level-gen behaviour).
		check(DungeonTileSheet::floorTile(Terrain::WATER),
		      "floorTile: WATER is special-cased");
		check(DungeonTileSheet::floorTile(Terrain::EMPTY), "floorTile: EMPTY");
		check(!DungeonTileSheet::floorTile(Terrain::WALL), "floorTile: WALL");
		check(!DungeonTileSheet::floorTile(Terrain::CHASM), "floorTile: CHASM");
		check(!DungeonTileSheet::floorTile(Terrain::LOCKED_EXIT),
		      "floorTile: LOCKED_EXIT is a visual above CHASM");

		// wallStitcheable(): the seven-entry Java array.
		check(DungeonTileSheet::wallStitcheable(Terrain::WALL), "stitch WALL");
		check(DungeonTileSheet::wallStitcheable(Terrain::WALL_DECO),
		      "stitch WALL_DECO");
		check(DungeonTileSheet::wallStitcheable(Terrain::SECRET_DOOR),
		      "stitch SECRET_DOOR");
		check(DungeonTileSheet::wallStitcheable(Terrain::LOCKED_EXIT),
		      "stitch LOCKED_EXIT");
		check(DungeonTileSheet::wallStitcheable(Terrain::UNLOCKED_EXIT),
		      "stitch UNLOCKED_EXIT");
		check(DungeonTileSheet::wallStitcheable(Terrain::BOOKSHELF),
		      "stitch BOOKSHELF");
		check(DungeonTileSheet::wallStitcheable(DungeonTileSheet::NULL_TILE),
		      "stitch NULL_TILE");
		check(!DungeonTileSheet::wallStitcheable(Terrain::DOOR),
		      "no stitch DOOR");
		check(!DungeonTileSheet::wallStitcheable(Terrain::EMPTY),
		      "no stitch EMPTY");

		// directFlatVisuals.
		checkEqInt(DungeonTileSheet::directFlatVisual(Terrain::WALL),
		           DungeonTileSheet::FLAT_WALL, "flat: WALL");
		checkEqInt(DungeonTileSheet::directFlatVisual(Terrain::DOOR),
		           DungeonTileSheet::FLAT_DOOR, "flat: DOOR");
		checkEqInt(DungeonTileSheet::directFlatVisual(Terrain::OPEN_DOOR),
		           DungeonTileSheet::FLAT_DOOR_OPEN, "flat: OPEN_DOOR");
		checkEqInt(DungeonTileSheet::directFlatVisual(Terrain::LOCKED_DOOR),
		           DungeonTileSheet::FLAT_DOOR_LOCKED, "flat: LOCKED_DOOR");
		checkEqInt(DungeonTileSheet::directFlatVisual(Terrain::HERO_LKD_DR),
		           DungeonTileSheet::FLAT_DOOR_LOCKED, "flat: HERO_LKD_DR");
		checkEqInt(DungeonTileSheet::directFlatVisual(Terrain::CRYSTAL_DOOR),
		           DungeonTileSheet::FLAT_DOOR_CRYSTAL, "flat: CRYSTAL_DOOR");
		checkEqInt(DungeonTileSheet::directFlatVisual(Terrain::WALL_DECO),
		           DungeonTileSheet::FLAT_WALL_DECO, "flat: WALL_DECO");
		checkEqInt(DungeonTileSheet::directFlatVisual(Terrain::BOOKSHELF),
		           DungeonTileSheet::FLAT_BOOKSHELF, "flat: BOOKSHELF");
		checkEqInt(DungeonTileSheet::directFlatVisual(Terrain::ALCHEMY),
		           DungeonTileSheet::FLAT_ALCHEMY_POT, "flat: ALCHEMY");
		checkEqInt(DungeonTileSheet::directFlatVisual(Terrain::BARRICADE),
		           DungeonTileSheet::FLAT_BARRICADE, "flat: BARRICADE");
		checkEqInt(DungeonTileSheet::directFlatVisual(Terrain::HIGH_GRASS),
		           DungeonTileSheet::FLAT_HIGH_GRASS, "flat: HIGH_GRASS");
		checkEqInt(DungeonTileSheet::directFlatVisual(Terrain::FURROWED_GRASS),
		           DungeonTileSheet::FLAT_FURROWED_GRASS, "flat: FURROWED_GRASS");
		checkEqInt(DungeonTileSheet::directFlatVisual(Terrain::STATUE),
		           DungeonTileSheet::FLAT_STATUE, "flat: STATUE");
		checkEqInt(DungeonTileSheet::directFlatVisual(Terrain::STATUE_SP),
		           DungeonTileSheet::FLAT_STATUE_SP, "flat: STATUE_SP");
		checkEqInt(DungeonTileSheet::directFlatVisual(Terrain::REGION_DECO),
		           DungeonTileSheet::FLAT_REGION_DECO, "flat: REGION_DECO");
		checkEqInt(DungeonTileSheet::directFlatVisual(Terrain::REGION_DECO_ALT),
		           DungeonTileSheet::FLAT_REGION_DECO_ALT,
		           "flat: REGION_DECO_ALT");
		checkEqInt(DungeonTileSheet::directFlatVisual(Terrain::MINE_CRYSTAL),
		           DungeonTileSheet::FLAT_MINE_CRYSTAL, "flat: MINE_CRYSTAL");
		checkEqInt(DungeonTileSheet::directFlatVisual(Terrain::MINE_BOULDER),
		           DungeonTileSheet::FLAT_MINE_BOULDER, "flat: MINE_BOULDER");
		checkEqInt(DungeonTileSheet::directFlatVisual(Terrain::SECRET_DOOR),
		           DungeonTileSheet::FLAT_WALL, "flat: SECRET_DOOR is WALL");
		checkEqInt(DungeonTileSheet::directFlatVisual(Terrain::EMPTY),
		           DungeonTileSheet::NULL_TILE,
		           "flat: EMPTY has no entry (Java null)");
	}

	// ================================================================ part 4
	// getVisualWithAlts / setupVariance.
	{
		const std::vector<int8_t> savedVariance = DungeonTileSheet::tileVariance;
		DungeonTileSheet::tileVariance = {10, 30, 60, 0, 99};

		checkEqInt(DungeonTileSheet::getVisualWithAlts(
		               DungeonTileSheet::FLOOR, 0),
		           DungeonTileSheet::FLOOR_ALT_1,
		           "alts: floor variance 10 picks alt 1");
		checkEqInt(DungeonTileSheet::getVisualWithAlts(
		               DungeonTileSheet::FLOOR, 1),
		           DungeonTileSheet::FLOOR_ALT_1,
		           "alts: floor variance 30 picks alt 1");
		checkEqInt(DungeonTileSheet::getVisualWithAlts(
		               DungeonTileSheet::FLOOR, 3),
		           DungeonTileSheet::FLOOR_ALT_2,
		           "alts: floor variance 0 applies both");
		checkEqInt(DungeonTileSheet::getVisualWithAlts(
		               DungeonTileSheet::FLOOR, 4),
		           DungeonTileSheet::FLOOR, "alts: floor variance 99 keeps base");
		checkEqInt(DungeonTileSheet::getVisualWithAlts(
		               DungeonTileSheet::GRASS, 1),
		           DungeonTileSheet::GRASS_ALT, "alts: grass picks alt");
		checkEqInt(DungeonTileSheet::getVisualWithAlts(
		               DungeonTileSheet::GRASS, 2),
		           DungeonTileSheet::GRASS, "alts: grass keeps base");
		checkEqInt(DungeonTileSheet::getVisualWithAlts(
		               DungeonTileSheet::FLAT_WALL, 1),
		           DungeonTileSheet::FLAT_WALL_ALT, "alts: flat wall picks alt");
		checkEqInt(DungeonTileSheet::getVisualWithAlts(
		               DungeonTileSheet::DOOR_OVERHANG, 0),
		           DungeonTileSheet::DOOR_OVERHANG,
		           "alts: a visual without alts is unchanged");

		// setupVariance(): Java's Random draws are deterministic per seed.
		DungeonTileSheet::setupVariance(8, 42);
		const std::vector<int8_t> first = DungeonTileSheet::tileVariance;
		checkEqInt(static_cast<int>(first.size()), 8, "variance: size");
		bool inRange = true;
		for (const int8_t v : first) {
			if (v < 0 || v >= 100) inRange = false;
		}
		check(inRange, "variance: values are bytes in [0,100)");
		DungeonTileSheet::setupVariance(8, 42);
		check(DungeonTileSheet::tileVariance == first,
		      "variance: same seed gives the same bytes");

		DungeonTileSheet::tileVariance = savedVariance;
	}

	// ================================================================ part 5
	// DungeonWallsTilemap.
	const spd::Ref<Level> oldLevel = Dungeon::level;
	const int32_t oldDepth = Dungeon::depth;
	const int32_t oldBranch = Dungeon::branch;
	const std::vector<int8_t> oldVariance = DungeonTileSheet::tileVariance;

	auto level = spd::makeRef<TestLevel>();
	level->setSize(7, 7);
	clearMap(*level);
	Dungeon::level = level;
	Dungeon::depth = 1;
	Dungeon::branch = 0;
	DungeonTileSheet::tileVariance.assign(100, 99);

	// A 16x16 texture gives the film its frame 0 (16x16 cells).
	auto tileBmp = spd::makeRef<Bitmap>(16, 16, 0xFFFFFFFFu);
	auto tileTex = spd::makeRef<Texture>(tileBmp);

	// The constructor clears skipCells, like Java.
	DungeonWallsTilemap::skipCells.add(1234);
	{
		ProbeWalls walls(tileTex);
		check(DungeonWallsTilemap::skipCells.isEmpty(),
		      "ctor clears skipCells");
		checkEqInt(walls.gridWidth(), 7, "ctor maps the level width");
		checkEqInt(walls.tileCount(), 49, "ctor maps every level cell");

		// --- internal wall stitching: the four neighbours land in their own
		// slots (right +1, rightBelow +2, leftBelow +4, left +8).
		clearMap(*level);
		level->map[24] = Terrain::WALL;
		level->map[31] = Terrain::WALL;
		remap(walls, *level);
		const int internalBase = DungeonTileSheet::stitchInternalWallTile(
		    Terrain::WALL, Terrain::WALL, Terrain::WALL, Terrain::WALL,
		    Terrain::WALL, Terrain::WALL);
		checkEqInt(walls.dataAt(24), internalBase + 15,
		           "walls: internal wall, every side open");
		level->map[25] = Terrain::WALL;  // right
		remap(walls, *level);
		checkEqInt(walls.dataAt(24), internalBase + 14,
		           "walls: right neighbour stitches (+1)");
		level->map[32] = Terrain::WALL;  // right below
		remap(walls, *level);
		checkEqInt(walls.dataAt(24), internalBase + 12,
		           "walls: right-below neighbour stitches (+2)");
		level->map[30] = Terrain::WALL;  // left below
		remap(walls, *level);
		checkEqInt(walls.dataAt(24), internalBase + 8,
		           "walls: left-below neighbour stitches (+4)");
		level->map[23] = Terrain::WALL;  // left
		remap(walls, *level);
		checkEqInt(walls.dataAt(24), internalBase,
		           "walls: left neighbour stitches (+8)");

		// --- a wall above a door is the sideways door face.
		clearMap(*level);
		level->map[24] = Terrain::WALL;
		level->map[31] = Terrain::DOOR;
		remap(walls, *level);
		checkEqInt(walls.dataAt(24), DungeonTileSheet::DOOR_SIDEWAYS,
		           "walls: sideways door");
		level->map[31] = Terrain::LOCKED_DOOR;
		remap(walls, *level);
		checkEqInt(walls.dataAt(24), DungeonTileSheet::DOOR_SIDEWAYS_LOCKED,
		           "walls: sideways locked door");
		level->map[31] = Terrain::HERO_LKD_DR;
		remap(walls, *level);
		checkEqInt(walls.dataAt(24), DungeonTileSheet::DOOR_SIDEWAYS_LOCKED,
		           "walls: sideways hero-locked door");
		level->map[31] = Terrain::CRYSTAL_DOOR;
		remap(walls, *level);
		checkEqInt(walls.dataAt(24), DungeonTileSheet::DOOR_SIDEWAYS_CRYSTAL,
		           "walls: sideways crystal door");
		level->map[31] = Terrain::OPEN_DOOR;
		remap(walls, *level);
		checkEqInt(walls.dataAt(24), DungeonTileSheet::NULL_TILE,
		           "walls: an open door below draws nothing");

		// --- exits underhang on their own cell.
		clearMap(*level);
		level->map[24] = Terrain::LOCKED_EXIT;
		remap(walls, *level);
		checkEqInt(walls.dataAt(24), DungeonTileSheet::EXIT_UNDERHANG,
		           "walls: locked exit underhangs");
		level->map[24] = Terrain::UNLOCKED_EXIT;
		remap(walls, *level);
		checkEqInt(walls.dataAt(24), DungeonTileSheet::EXIT_UNDERHANG,
		           "walls: unlocked exit underhangs");

		// --- a floor above a wall is an overhang stitched left/right-below.
		clearMap(*level);
		level->map[31] = Terrain::WALL;
		remap(walls, *level);
		const int overhangBase = DungeonTileSheet::stitchWallOverhangTile(
		    Terrain::EMPTY, Terrain::WALL, Terrain::WALL, Terrain::WALL);
		checkEqInt(walls.dataAt(24), overhangBase + 3,
		           "walls: overhang above a wall, both sides open");
		level->map[32] = Terrain::WALL;
		remap(walls, *level);
		checkEqInt(walls.dataAt(24), overhangBase + 2,
		           "walls: overhang right-below stitches (+1)");
		level->map[30] = Terrain::WALL;
		remap(walls, *level);
		checkEqInt(walls.dataAt(24), overhangBase,
		           "walls: overhang left-below stitches (+2)");

		// --- door overhangs.
		clearMap(*level);
		level->map[31] = Terrain::DOOR;
		remap(walls, *level);
		checkEqInt(walls.dataAt(24), DungeonTileSheet::DOOR_OVERHANG,
		           "walls: door overhang");
		level->map[31] = Terrain::LOCKED_DOOR;
		remap(walls, *level);
		checkEqInt(walls.dataAt(24), DungeonTileSheet::DOOR_OVERHANG,
		           "walls: locked door overhang");
		level->map[31] = Terrain::HERO_LKD_DR;
		remap(walls, *level);
		checkEqInt(walls.dataAt(24), DungeonTileSheet::DOOR_OVERHANG,
		           "walls: hero-locked door overhang");
		level->map[31] = Terrain::OPEN_DOOR;
		remap(walls, *level);
		checkEqInt(walls.dataAt(24), DungeonTileSheet::DOOR_OVERHANG_OPEN,
		           "walls: open door overhang");
		level->map[31] = Terrain::CRYSTAL_DOOR;
		remap(walls, *level);
		checkEqInt(walls.dataAt(24), DungeonTileSheet::DOOR_OVERHANG_CRYSTAL,
		           "walls: crystal door overhang");

		// --- the remaining overhang kinds.
		clearMap(*level);
		level->map[31] = Terrain::STATUE;
		remap(walls, *level);
		checkEqInt(walls.dataAt(24), DungeonTileSheet::STATUE_OVERHANG,
		           "walls: statue overhang");
		level->map[31] = Terrain::STATUE_SP;
		remap(walls, *level);
		checkEqInt(walls.dataAt(24), DungeonTileSheet::STATUE_SP_OVERHANG,
		           "walls: special statue overhang");
		level->map[31] = Terrain::REGION_DECO;
		remap(walls, *level);
		checkEqInt(walls.dataAt(24), DungeonTileSheet::REGION_DECO_OVERHANG,
		           "walls: region deco overhang");
		level->map[31] = Terrain::REGION_DECO_ALT;
		remap(walls, *level);
		checkEqInt(walls.dataAt(24), DungeonTileSheet::REGION_DECO_ALT_OVERHANG,
		           "walls: alt region deco overhang");
		level->map[31] = Terrain::ALCHEMY;
		remap(walls, *level);
		checkEqInt(walls.dataAt(24), DungeonTileSheet::ALCHEMY_POT_OVERHANG,
		           "walls: alchemy pot overhang");
		level->map[31] = Terrain::BARRICADE;
		remap(walls, *level);
		checkEqInt(walls.dataAt(24), DungeonTileSheet::BARRICADE_OVERHANG,
		           "walls: barricade overhang");
		level->map[31] = Terrain::MINE_CRYSTAL;
		remap(walls, *level);
		checkEqInt(walls.dataAt(24),
		           DungeonTileSheet::MINE_CRYSTAL_OVERHANG_BLUE,
		           "walls: mine crystal overhang");
		level->map[31] = Terrain::MINE_BOULDER;
		remap(walls, *level);
		checkEqInt(walls.dataAt(24), DungeonTileSheet::MINE_BOULDER_OVERHANG,
		           "walls: mine boulder overhang");

		// --- grass overhangs go through getVisualWithAlts with the cell below.
		DungeonTileSheet::tileVariance.assign(100, 99);
		clearMap(*level);
		level->map[31] = Terrain::HIGH_GRASS;
		remap(walls, *level);
		checkEqInt(walls.dataAt(24), DungeonTileSheet::HIGH_GRASS_OVERHANG,
		           "walls: high grass overhang, no alt");
		level->map[31] = Terrain::FURROWED_GRASS;
		remap(walls, *level);
		checkEqInt(walls.dataAt(24), DungeonTileSheet::FURROWED_OVERHANG,
		           "walls: furrowed grass overhang, no alt");
		DungeonTileSheet::tileVariance.assign(100, 0);
		level->map[31] = Terrain::HIGH_GRASS;
		remap(walls, *level);
		checkEqInt(walls.dataAt(24),
		           DungeonTileSheet::HIGH_GRASS_OVERHANG_ALT,
		           "walls: high grass overhang picks the alt");
		level->map[31] = Terrain::FURROWED_GRASS;
		remap(walls, *level);
		checkEqInt(walls.dataAt(24), DungeonTileSheet::FURROWED_OVERHANG_ALT,
		           "walls: furrowed grass overhang picks the alt");
		DungeonTileSheet::tileVariance.assign(100, 99);

		// --- skipCells suppresses a cell after the next refresh.
		clearMap(*level);
		level->map[31] = Terrain::WALL;
		remap(walls, *level);
		check(walls.dataAt(24) != -1, "walls: overhang before skip");
		DungeonWallsTilemap::skipCells.add(24);
		walls.updateMapCell(24);
		checkEqInt(walls.dataAt(24), -1, "walls: skipCells suppresses");
		DungeonWallsTilemap::skipCells.remove(24);
		walls.updateMapCell(24);
		check(walls.dataAt(24) != -1, "walls: removing the skip restores it");

		// --- flat is never drawn by this layer.
		checkEqInt(walls.visualFor(24, Terrain::WALL, true), -1,
		           "walls: flat returns -1");
		checkEqInt(walls.visualFor(24, Terrain::WALL, false),
		           DungeonTileSheet::stitchInternalWallTile(
		               Terrain::WALL, Terrain::EMPTY, Terrain::EMPTY,
		               Terrain::WALL, Terrain::EMPTY, Terrain::EMPTY),
		           "walls: non-flat goes through the stitcher");

		// --- hit testing is always true, like Java's overrides.
		check(walls.overlapsPoint(1, 1), "walls: overlapsPoint");
		check(walls.overlapsScreenPoint(1, 1), "walls: overlapsScreenPoint");
	}

	Dungeon::level = oldLevel;
	Dungeon::depth = oldDepth;
	Dungeon::branch = oldBranch;
	DungeonTileSheet::tileVariance = oldVariance;

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("dungeon_walls_tilemap: all %d checks passed\n", g_checks);
	return 0;
}
