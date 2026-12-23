// Tests for Wave 77 lane C: the GridTileMap wiring in GameScene.
//
// WHAT THIS PINS
//  1. The scene creates a GridTileMap (Java's `visualGrid`,
//     GameScene.java:163/270-271) and adds it to the terrain group in Java's
//     paint order: terrain < visual grid < occlusion.
//  2. The grid layer is mapped to the level (width and data length) and draws
//     at the world scale.
//  3. GameScene::updateMap() re-resolves the grid: floor cells of matching
//     checkerboard parity show SPDSettings.visualGrid(), mismatched parity and
//     non-floors draw nothing (-1). The setting -1 draws nothing anywhere.
//  4. The grid follows the terrain: a cell rewritten to WALL loses its grid
//     visual on the next updateMap(), and gets it back when it is a floor
//     again.
//  5. GameScene::updateMap(cell) updates the grid for that cell.
//  6. SPDSettings::visualGrid(int) refreshes the scene immediately, like
//     Java's setter (SPDSettings.java: GameScene.updateMap()).
//
// No gtest: plain checks and a nonzero exit.

#include <cstddef>
#include <cstdio>

#include "hal/hal.h"
#include "hal_stub.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDSettings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTerrainTilemap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTilemap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/GridTileMap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/WallOcclusionTilemap.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Group.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Dungeon;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::SPDSettings;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::Char;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::hero::Hero;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::Level;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::Terrain;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::GameScene;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::tiles::DungeonTilemap;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::tiles::GridTileMap;
using spd::game::com::watabou::noosa::Game;
using spd::game::com::watabou::noosa::Gizmo;
using spd::game::com::watabou::noosa::Group;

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

void checkEq(int got, int want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %d, want %d)\n", what, got, want);
		++g_failures;
	}
}

// Dungeon.hero as a Char: Actor::init() (seeded by GameScene::create) adds the
// hero, and Mob::onAdd() asks for the hero through Dungeon::heroChar().
Char* heroAsChar() {
	return Dungeon::hero.get();
}

// The smallest concrete Level: Level is abstract (build/createMobs/
// createItems). The dotted name drives the `instanceof` branches.
class TestLevel : public Level {
public:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
	const char* javaClassName() const override {
		return "com.shatteredpixel.shatteredpixeldungeon.levels."
		       "TestLevelWave77Grid";
	}
};

int indexOf(const Group& group, const Gizmo* target) {
	for (int i = 0; i < group.length; i++) {
		if (group.get(i).get() == target) return i;
	}
	return -1;
}

int finish() {
	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave77 grid wiring: all %d checks passed\n", g_checks);
	return 0;
}

}  // namespace

int main() {
	hal_stub_reset_display();
	hal_stub_reset_input();
	hal_display_init(480, 320);

	const int oldGrid = SPDSettings::visualGrid();

	// ------------------------------------------------------------ the level
	// 10x10: solid border, open interior. On a 10-wide map cell pos has
	// x = pos % 10 and y = pos / 10, so the checkerboard parity test
	// (x % 2 == y % 2) selects (4,4) and rejects (5,4).
	const int kWidth = 10;
	const int kMatched = 4 * kWidth + 4;    // (4,4): 4 % 2 == 4 % 2
	const int kMismatched = 4 * kWidth + 5; // (5,4): 5 % 2 != 4 % 2
	const int kWallCell = 4 * kWidth + 6;   // (6,4): matched parity, wall
	const int kHeroCell = 8 * kWidth + 2;   // (2,8)

	auto level = spd::makeRef<TestLevel>();
	level->setSize(kWidth, kWidth);
	for (int y = 0; y < kWidth; ++y) {
		for (int x = 0; x < kWidth; ++x) {
			const bool border =
			    x == 0 || y == 0 || x == kWidth - 1 || y == kWidth - 1;
			level->map[static_cast<size_t>(y * kWidth + x)] =
			    border ? Terrain::WALL : Terrain::EMPTY;
		}
	}
	level->map[static_cast<size_t>(kWallCell)] = Terrain::WALL;
	level->buildFlagMaps();
	level->cleanWalls();

	Dungeon::level = level;
	Dungeon::hero = spd::makeRef<Hero>();
	Dungeon::hero->pos = kHeroCell;
	Dungeon::setHeroCharProvider(&heroAsChar);
	Dungeon::depth = 1;
	Dungeon::observe();

	Game game(&GameScene::createScene, 480, 320);
	game.create();
	game.setFrameDelta(1.0f / 60.0f);
	for (int frame = 0; frame < 40; ++frame) {
		game.render();
	}

	check(GameScene::scene != nullptr, "the GameScene boots");
	if (GameScene::scene == nullptr) {
		game.destroy();
		SPDSettings::visualGrid(oldGrid);
		Dungeon::hero = nullptr;
		Dungeon::setHeroCharProvider(nullptr);
		Dungeon::level = nullptr;
		return finish();
	}
	GameScene* const active = GameScene::scene;
	GridTileMap* const grid = active->visualGridTilemap();

	// ------------------------------------ 1: the layer and its paint order
	check(grid != nullptr, "the scene owns a GridTileMap");
	if (grid == nullptr) {
		game.destroy();
		SPDSettings::visualGrid(oldGrid);
		Dungeon::hero = nullptr;
		Dungeon::setHeroCharProvider(nullptr);
		Dungeon::level = nullptr;
		return finish();
	}
	check(grid->parent == active->terrain.get(),
	      "the grid layer is in the terrain group");

	Group* const terrain = active->terrain.get();
	const int iTerrain = indexOf(*terrain, active->terrainTilemap());
	const int iGrid = indexOf(*terrain, static_cast<Gizmo*>(grid));
	const int iOcclusion =
	    indexOf(*terrain, static_cast<Gizmo*>(active->occlusionTilemap()));
	check(iTerrain >= 0 && iGrid >= 0 && iOcclusion >= 0,
	      "the grid sits between the terrain and occlusion layers");
	check(iTerrain < iGrid && iGrid < iOcclusion,
	      "the grid keeps Java's paint order");

	// ------------------------------------------------ 2: mapped to the level
	// The tilemap's protected mapWidth/data are pinned through the drawn
	// extent: one DungeonTilemap::SIZE cell per level column and row.
	checkEq(static_cast<int>(grid->widthScaled()),
	        DungeonTilemap::SIZE * kWidth, "the grid spans the level width");
	checkEq(static_cast<int>(grid->heightScaled()),
	        DungeonTilemap::SIZE * kWidth, "the grid spans the level height");
	check(grid->scale.x == 1.0f && grid->scale.y == 1.0f,
	      "the grid draws at the world scale");

	// -------------------------------- 3: updateMap() resolves the setting
	SPDSettings::visualGrid(-1);
	GameScene::updateMap();
	checkEq(grid->visualAt(kMatched), -1,
	        "grid off: a matching-parity floor draws nothing");

	SPDSettings::visualGrid(0);
	GameScene::updateMap();
	checkEq(grid->visualAt(kMatched), 0,
	        "grid 0: a matching-parity floor is the setting");
	checkEq(grid->visualAt(kMismatched), -1,
	        "grid 0: a mismatched-parity floor draws nothing");
	checkEq(grid->visualAt(kWallCell), -1, "grid 0: a wall draws nothing");

	SPDSettings::visualGrid(2);
	GameScene::updateMap();
	checkEq(grid->visualAt(kMatched), 2,
	        "grid 2: the floor visual follows the setting");

	// ---------------------------------- 4: the grid follows the terrain
	SPDSettings::visualGrid(0);
	level->map[static_cast<size_t>(kMatched)] = Terrain::WALL;
	GameScene::updateMap();
	checkEq(grid->visualAt(kMatched), -1,
	        "a cell turned into a wall loses its grid visual");

	level->map[static_cast<size_t>(kMatched)] = Terrain::EMPTY;
	GameScene::updateMap();
	checkEq(grid->visualAt(kMatched), 0,
	        "a cell turned back into a floor gets it back");

	// ------------------------------- 5: the per-cell updateMap(cell) path
	level->map[static_cast<size_t>(kMatched)] = Terrain::WALL;
	GameScene::updateMap(kMatched);
	checkEq(grid->visualAt(kMatched), -1,
	        "updateMap(cell) updates the grid for that cell");

	level->map[static_cast<size_t>(kMatched)] = Terrain::EMPTY;
	GameScene::updateMap(kMatched);
	checkEq(grid->visualAt(kMatched), 0,
	        "updateMap(cell) restores the grid visual");

	// ------------------- 6: the settings setter refreshes the scene itself
	// Java: SPDSettings.visualGrid(int) ends with GameScene.updateMap().
	SPDSettings::visualGrid(-1);
	checkEq(grid->visualAt(kMatched), -1,
	        "the visualGrid setter refreshes the scene immediately");
	SPDSettings::visualGrid(2);
	checkEq(grid->visualAt(kMatched), 2,
	        "the setter pushes a new setting to the grid");

	SPDSettings::visualGrid(oldGrid);
	game.destroy();
	Dungeon::hero = nullptr;
	Dungeon::setHeroCharProvider(nullptr);
	Dungeon::level = nullptr;

	return finish();
}
