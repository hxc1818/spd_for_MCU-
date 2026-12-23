// Tests for the GridTileMap port.
//
// WHAT THIS PINS
//   * the constructor maps Dungeon.level and resolves every cell through
//     getTileVisual() (gridSetting is read by the updateMap() override);
//   * the checkerboard parity gate: (pos % width) % 2 must equal
//     (pos / width) % 2;
//   * gridSetting == -1 draws nothing;
//   * floors (DungeonTileSheet.floorTile, high grass, furrowed grass) get the
//     plain grid visual;
//   * doors: 12+gridSetting when the cell above is wall-stitcheable,
//     8+gridSetting for an open door, 4+gridSetting otherwise;
//   * any other terrain draws nothing.
//
// No gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDSettings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/GridTileMap.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Texture.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Dungeon;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::SPDSettings;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::Level;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::Terrain;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::tiles::GridTileMap;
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
		return "com.shatteredpixel.shatteredpixeldungeon.levels.TestLevelGrid";
	}
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
};

// Exposes the protected per-cell visual resolver.
class ProbeGrid : public GridTileMap {
public:
	explicit ProbeGrid(const spd::Ref<Texture>& tex) : GridTileMap(tex) {}

	int visualFor(int pos, int tile, bool flat) {
		return getTileVisual(pos, tile, flat);
	}
};

void clearMap(TestLevel& level) {
	for (int i = 0; i < level.length(); i++) {
		level.map[static_cast<size_t>(i)] = Terrain::EMPTY;
	}
}

}  // namespace

int main() {
	const spd::Ref<Level> oldLevel = Dungeon::level;
	const int oldGrid = SPDSettings::visualGrid();

	auto level = spd::makeRef<TestLevel>();
	level->setSize(7, 7);
	clearMap(*level);
	Dungeon::level = level;

	// 128x128 gives the film 64 frames, enough for every grid visual tested.
	auto tileBmp = spd::makeRef<Bitmap>(128, 128, 0xFFFFFFFFu);
	auto tileTex = spd::makeRef<Texture>(tileBmp);

	// pos 24 on a 7-wide map: 24 % 7 == 3 and 24 / 7 == 3, parity matches.
	const int matched = 24;
	// pos 25: 25 % 7 == 4 vs 25 / 7 == 3, parity differs.
	const int mismatched = 25;

	// ------------------------------------------------------------ grid off
	SPDSettings::visualGrid(-1);
	{
		ProbeGrid grid(tileTex);
		checkEqInt(grid.visualFor(matched, Terrain::EMPTY, false), -1,
		           "grid off: a floor draws nothing");
		checkEqInt(grid.visualAt(matched), -1,
		           "grid off: the mapped data is -1");
	}

	// --------------------------------------------------------- grid value 0
	SPDSettings::visualGrid(0);
	{
		ProbeGrid grid(tileTex);
		checkEqInt(grid.visualFor(matched, Terrain::EMPTY, false), 0,
		           "grid 0: a matched-parity floor is gridSetting");
		checkEqInt(grid.visualFor(mismatched, Terrain::EMPTY, false), -1,
		           "grid 0: a mismatched-parity floor draws nothing");
		checkEqInt(grid.visualAt(matched), 0,
		           "grid 0: updateMap filled data with the visual");

		checkEqInt(grid.visualFor(matched, Terrain::HIGH_GRASS, false), 0,
		           "grid 0: high grass is a floor");
		checkEqInt(grid.visualFor(matched, Terrain::FURROWED_GRASS, false), 0,
		           "grid 0: furrowed grass is a floor");

		// Doors: the cell above decides the variant.
		level->map[static_cast<size_t>(matched)] = Terrain::DOOR;
		level->map[static_cast<size_t>(matched - 7)] = Terrain::WALL;
		{
			const std::vector<int> cells(level->map.begin(), level->map.end());
			grid.map(cells, level->width());
		}
		checkEqInt(grid.visualFor(matched, Terrain::DOOR, false), 12,
		           "door: a wall above is 12+gridSetting");

		level->map[static_cast<size_t>(matched - 7)] = Terrain::EMPTY;
		{
			const std::vector<int> cells(level->map.begin(), level->map.end());
			grid.map(cells, level->width());
		}
		checkEqInt(grid.visualFor(matched, Terrain::DOOR, false), 4,
		           "door: no wall above is 4+gridSetting");
		checkEqInt(grid.visualFor(matched, Terrain::OPEN_DOOR, false), 8,
		           "open door: no wall above is 8+gridSetting");

		// Anything that is neither floor nor door draws nothing.
		checkEqInt(grid.visualFor(matched, Terrain::WALL, false), -1,
		           "wall: draws nothing");
		checkEqInt(grid.visualFor(matched, Terrain::CHASM, false), -1,
		           "chasm: draws nothing");
	}

	// --------------------------------------------------------- grid value 2
	SPDSettings::visualGrid(2);
	{
		ProbeGrid grid(tileTex);
		checkEqInt(grid.visualFor(matched, Terrain::EMPTY, false), 2,
		           "grid 2: the floor visual follows gridSetting");
		checkEqInt(grid.visualFor(matched, Terrain::OPEN_DOOR, false), 10,
		           "grid 2: an open door is 8+gridSetting");
	}

	SPDSettings::visualGrid(oldGrid);
	Dungeon::level = oldLevel;

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("grid_tilemap: all %d checks passed\n", g_checks);
	return 0;
}
