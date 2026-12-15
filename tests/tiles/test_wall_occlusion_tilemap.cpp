// Tests for the WallOcclusionTilemap port.
//
// WHAT THIS PINS
//   * the constructor maps Dungeon.level;
//   * non-discoverable and outside-the-map cells are CLEARED;
//   * doors: DOOR_HORIZ when walls flank the door, DOOR_VERT otherwise, plus
//     8 per region ((depth-1)%5+1);
//   * walls and pit cells contribute nothing;
//   * the floor branch: a wall above adds WALL_ABOVE, then the left/right
//     modifiers (wall beside = 2/16, below = 1/8, both = 4/32, above = 3/24);
//   * the ALCHEMY exception (no wall-above modifier, so water shows through).
//
// The ids are private in Java (and stay private in the port), so the expected
// values are written as literals with the Java constant names in comments.
//
// No gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/WallOcclusionTilemap.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Texture.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Dungeon;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::Level;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::Terrain;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::tiles::WallOcclusionTilemap;
using spd::game::com::watabou::noosa::Bitmap;
using spd::game::com::watabou::noosa::Texture;

namespace {

int g_failures = 0;
int g_checks = 0;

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
		return "com.shatteredpixel.shatteredpixeldungeon.levels.TestLevelOcclusion";
	}
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
};

// Exposes the protected Tilemap grid for the checks.
class ProbeOcclusion : public WallOcclusionTilemap {
public:
	explicit ProbeOcclusion(const spd::Ref<Texture>& tex)
	    : WallOcclusionTilemap(tex) {}

	int dataAt(int pos) const { return data[static_cast<size_t>(pos)]; }
	int tileCount() const { return size; }
	int visualFor(int pos, int tile, bool flat = false) {
		return getTileVisual(pos, tile, flat);
	}
};

void clearMap(TestLevel& level) {
	for (int i = 0; i < level.length(); i++) {
		level.map[static_cast<size_t>(i)] = Terrain::EMPTY;
	}
}

void remap(ProbeOcclusion& occlusion, const TestLevel& level) {
	const std::vector<int> cells(level.map.begin(), level.map.end());
	occlusion.map(cells, level.width());
}

}  // namespace

int main() {
	const spd::Ref<Level> oldLevel = Dungeon::level;
	const int32_t oldDepth = Dungeon::depth;
	const int32_t oldBranch = Dungeon::branch;

	auto level = spd::makeRef<TestLevel>();
	level->setSize(7, 7);
	clearMap(*level);
	level->discoverable.assign(static_cast<size_t>(level->length()), 1);
	Dungeon::level = level;
	Dungeon::depth = 1;
	Dungeon::branch = 0;

	auto tileBmp = spd::makeRef<Bitmap>(16, 16, 0xFFFFFFFFu);
	auto tileTex = spd::makeRef<Texture>(tileBmp);

	{
		ProbeOcclusion occlusion(tileTex);
		checkEqInt(occlusion.tileCount(), 49, "ctor maps every level cell");

		// ------------------------------------------------------------- door
		// region = (depth-1)%5+1 = 1: DOOR_HORIZ(7) + 8 = 15.
		level->map[24] = Terrain::DOOR;
		level->map[23] = Terrain::WALL;
		level->map[25] = Terrain::WALL;
		remap(occlusion, *level);
		checkEqInt(occlusion.dataAt(24), 15,
		           "door: walls both sides is DOOR_HORIZ + 8*region");
		level->map[23] = Terrain::EMPTY;
		remap(occlusion, *level);
		checkEqInt(occlusion.dataAt(24), 14,
		           "door: no left wall is DOOR_VERT + 8*region");
		// depth 7: region = (7-1)%5+1 = 2 -> 7 + 16 = 23.
		Dungeon::depth = 7;
		level->map[23] = Terrain::WALL;
		remap(occlusion, *level);
		checkEqInt(occlusion.dataAt(24), 23,
		           "door: region 2 shifts the row by 8");
		Dungeon::depth = 1;

		// --------------------------------------------------- visibility gate
		level->discoverable[24] = 0;
		remap(occlusion, *level);
		checkEqInt(occlusion.dataAt(24), 0,
		           "discoverable false is CLEARED");
		level->discoverable[24] = 1;
		checkEqInt(occlusion.visualFor(0, Terrain::DOOR), 0,
		           "outside the map is CLEARED");

		// --------------------------------------------- non-floor terrains
		level->map[23] = Terrain::EMPTY;
		level->map[25] = Terrain::EMPTY;
		level->map[24] = Terrain::WALL;
		remap(occlusion, *level);
		checkEqInt(occlusion.dataAt(24), 0, "wall: contributes nothing");
		level->map[24] = Terrain::EMPTY;
		level->pit[24] = 1;
		remap(occlusion, *level);
		checkEqInt(occlusion.dataAt(24), 0, "pit: contributes nothing");
		level->pit[24] = 0;

		// ------------------------------------------------ wall above branch
		level->map[17] = Terrain::WALL;  // above
		remap(occlusion, *level);
		checkEqInt(occlusion.dataAt(24), 40,
		           "above wall alone is WALL_ABOVE (40)");
		level->map[23] = Terrain::WALL;  // left
		remap(occlusion, *level);
		checkEqInt(occlusion.dataAt(24), 42,
		           "above + left is 40 + WALL_LEFT (2)");
		level->map[23] = Terrain::EMPTY;
		level->map[30] = Terrain::WALL;  // below-left
		remap(occlusion, *level);
		checkEqInt(occlusion.dataAt(24), 41,
		           "above + below-left is 40 + WALL_LEFT_BELOW (1)");
		level->map[30] = Terrain::EMPTY;
		level->map[25] = Terrain::WALL;  // right
		remap(occlusion, *level);
		checkEqInt(occlusion.dataAt(24), 56,
		           "above + right is 40 + WALL_RIGHT (16)");
		level->map[25] = Terrain::EMPTY;
		level->map[32] = Terrain::WALL;  // below-right
		remap(occlusion, *level);
		checkEqInt(occlusion.dataAt(24), 48,
		           "above + below-right is 40 + WALL_RIGHT_BELOW (8)");
		level->map[32] = Terrain::EMPTY;

		// --------------------------------------------- no wall above branch
		level->map[17] = Terrain::EMPTY;
		level->map[23] = Terrain::WALL;
		remap(occlusion, *level);
		checkEqInt(occlusion.dataAt(24), 2, "left wall is WALL_LEFT (2)");
		level->map[23] = Terrain::EMPTY;
		level->map[30] = Terrain::WALL;
		remap(occlusion, *level);
		checkEqInt(occlusion.dataAt(24), 1,
		           "below-left only is WALL_LEFT_BELOW (1)");
		level->map[16] = Terrain::WALL;  // above-left
		remap(occlusion, *level);
		checkEqInt(occlusion.dataAt(24), 4,
		           "below-left + above-left is WALL_LEFT_BOTH (4)");
		level->map[30] = Terrain::EMPTY;
		remap(occlusion, *level);
		checkEqInt(occlusion.dataAt(24), 3,
		           "above-left only is WALL_LEFT_ABOVE (3)");
		level->map[16] = Terrain::EMPTY;

		level->map[25] = Terrain::WALL;
		remap(occlusion, *level);
		checkEqInt(occlusion.dataAt(24), 16, "right wall is WALL_RIGHT (16)");
		level->map[25] = Terrain::EMPTY;
		level->map[32] = Terrain::WALL;
		remap(occlusion, *level);
		checkEqInt(occlusion.dataAt(24), 8,
		           "below-right only is WALL_RIGHT_BELOW (8)");
		level->map[18] = Terrain::WALL;  // above-right
		remap(occlusion, *level);
		checkEqInt(occlusion.dataAt(24), 32,
		           "below-right + above-right is WALL_RIGHT_BOTH (32)");
		level->map[32] = Terrain::EMPTY;
		remap(occlusion, *level);
		checkEqInt(occlusion.dataAt(24), 24,
		           "above-right only is WALL_RIGHT_ABOVE (24)");
		level->map[18] = Terrain::EMPTY;

		// A door above is not a wall for the branch.
		level->map[17] = Terrain::DOOR;
		remap(occlusion, *level);
		checkEqInt(occlusion.dataAt(24), 0,
		           "a door above does not count as a wall");

		// Everything together: wall above + left + right = 40+2+16.
		level->map[17] = Terrain::WALL;
		level->map[23] = Terrain::WALL;
		level->map[25] = Terrain::WALL;
		remap(occlusion, *level);
		checkEqInt(occlusion.dataAt(24), 58,
		           "above + left + right is 40+2+16");
		level->map[17] = Terrain::EMPTY;
		level->map[23] = Terrain::EMPTY;
		level->map[25] = Terrain::EMPTY;

		// ---------------------------------------------- ALCHEMY exception
		level->map[24] = Terrain::EMPTY;
		level->map[17] = Terrain::WALL;
		remap(occlusion, *level);
		checkEqInt(occlusion.dataAt(24), 40,
		           "alchemy contrast: EMPTY takes WALL_ABOVE");
		level->map[24] = Terrain::ALCHEMY;
		remap(occlusion, *level);
		checkEqInt(occlusion.dataAt(24), 0,
		           "alchemy: no wall-above modifier, so water shows through");
	}

	Dungeon::level = oldLevel;
	Dungeon::depth = oldDepth;
	Dungeon::branch = oldBranch;

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wall_occlusion_tilemap: all %d checks passed\n", g_checks);
	return 0;
}
