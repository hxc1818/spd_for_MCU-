// Tests for Wave 60 lane A: the world scale and the tilemap wiring.
//
// WHAT THIS PINS
//  1. The world scale is DungeonTilemap::SIZE: GameScene::TILE_PX == 16, the
//     terrain stack draws 1:1 (no scale factor), sprites are placed at the
//     same 16 px cell geometry, and FogOfWar keeps its own 16 px cell scale
//     (SIZE / PIX_PER_TILE) instead of being rescaled to the world.
//  2. The scene owns the raised-terrain, wall-occlusion and wall-blocking
//     layers, all in the terrain group in Java's relative paint order.
//  3. WallBlockingTilemap resolves a hidden floor above a visible wall to
//     BLOCK_BELOW (3), a visible wall with open neighbours to BLOCK_NONE (-1),
//     a visible floor to CLEARED (-2), and updateFog(cell, radius) recomputes
//     the affected cells.
//  4. RaisedTerrainTilemap draws raised high grass over a planted cell (the
//     plant frame stays on the features layer below it), follows
//     Dungeon.depth's region offset and honours the static skipCells set.
//  5. WallOcclusionTilemap shades the floor below a wall (WALL_ABOVE = 40).
//  6. The HallsBossLevel and MiningLevel branches of WallBlockingTilemap.
//
// No gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <vector>

#include "hal/hal.h"
#include "hal_stub.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Earthroot.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/HeroSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTerrainTilemap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTileSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTilemap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonWallsTilemap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/FogOfWar.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/RaisedTerrainTilemap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/TerrainFeaturesTilemap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/WallBlockingTilemap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/WallOcclusionTilemap.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Group.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/utils/PointF.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Dungeon;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::Char;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::hero::Hero;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::Level;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::Terrain;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::plants::Earthroot;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::GameScene;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::PixelScene;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::tiles::
    DungeonTileSheet;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::tiles::
    DungeonTilemap;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::tiles::FogOfWar;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::tiles::
    RaisedTerrainTilemap;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::tiles::
    WallBlockingTilemap;
using spd::game::com::watabou::noosa::Bitmap;
using spd::game::com::watabou::noosa::Game;
using spd::game::com::watabou::noosa::Gizmo;
using spd::game::com::watabou::noosa::Group;
using spd::game::com::watabou::noosa::Texture;
using spd::game::com::watabou::utils::PointF;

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

void checkNear(float got, float want, const char* what) {
	++g_checks;
	const float diff = got > want ? got - want : want - got;
	if (diff > 1e-5f) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what,
		             static_cast<double>(got), static_cast<double>(want));
		++g_failures;
	}
}

// Dungeon.hero as a Char: Actor::init() (seeded by GameScene::create) adds the
// hero, and Mob::onAdd() asks for the hero through Dungeon::heroChar(). A live
// run installs this provider in Dungeon::newGame(); this test builds its hero
// directly, so it installs the same seam.
Char* heroAsChar() {
	return Dungeon::hero.get();
}

// The smallest concrete Level: Level is abstract (build/createMobs/
// createItems). The dotted name drives the `instanceof` branches.
class TestLevel : public Level {
public:
	explicit TestLevel(const char* name) : name_(name) {}

	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
	const char* javaClassName() const override { return name_; }

private:
	const char* name_ = "com.shatteredpixel.shatteredpixeldungeon.levels.TestLevel";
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
	std::printf("wave60 tilemap wiring: all %d checks passed\n", g_checks);
	return 0;
}

}  // namespace

int main() {
	hal_stub_reset_display();
	hal_stub_reset_input();
	hal_display_init(480, 320);

	// ---------------------------------------------------------- the level
	// 10x10: solid border, open interior, plus
	//   * wall (3,2)      -- the occlusion probe is the floor (3,3) below it;
	//   * the wall-blocking pocket around (7,5): hidden floor H, visible wall
	//     V below it and walls left/right/left-below/right-below of H;
	//   * HIGH_GRASS with an Earthroot planted at (5,8).
	const int kWidth = 10;
	const int kOcclusionWall = 2 * kWidth + 3;   // (3,2)
	const int kOcclusionFloor = 3 * kWidth + 3;  // (3,3)
	const int kHiddenFloor = 5 * kWidth + 7;     // (7,5): H
	const int kVisibleWall = 6 * kWidth + 7;     // (7,6): V
	const int kVisibleFloor = 7 * kWidth + 8;    // (8,7)
	const int kPlantCell = 8 * kWidth + 5;       // (5,8)
	const int kHeroCell = 8 * kWidth + 2;        // (2,8)

	auto level = spd::makeRef<TestLevel>(
	    "com.shatteredpixel.shatteredpixeldungeon.levels."
	    "TestLevelWave60");
	level->setSize(kWidth, kWidth);
	for (int y = 0; y < kWidth; ++y) {
		for (int x = 0; x < kWidth; ++x) {
			const bool border =
			    x == 0 || y == 0 || x == kWidth - 1 || y == kWidth - 1;
			level->map[static_cast<size_t>(y * kWidth + x)] =
			    border ? Terrain::WALL : Terrain::EMPTY;
		}
	}
	level->map[static_cast<size_t>(kOcclusionWall)] = Terrain::WALL;
	level->map[static_cast<size_t>(kVisibleWall)] = Terrain::WALL;
	level->map[static_cast<size_t>(5 * kWidth + 6)] = Terrain::WALL;  // (6,5)
	level->map[static_cast<size_t>(5 * kWidth + 8)] = Terrain::WALL;  // (8,5)
	level->map[static_cast<size_t>(6 * kWidth + 6)] = Terrain::WALL;  // (6,6)
	level->map[static_cast<size_t>(6 * kWidth + 8)] = Terrain::WALL;  // (8,6)
	level->map[static_cast<size_t>(kPlantCell)] = Terrain::HIGH_GRASS;
	level->plants.put(kPlantCell, spd::makeRef<Earthroot>());
	level->buildFlagMaps();
	level->cleanWalls();

	Dungeon::level = level;
	Dungeon::hero = spd::makeRef<Hero>();
	Dungeon::hero->pos = kHeroCell;
	Dungeon::setHeroCharProvider(&heroAsChar);
	Dungeon::depth = 1;

	// Java's switchLevel observes before the GameScene boots. This test then
	// drives the fog arrays directly (below) to pin exact wall-blocking
	// states, but the observe keeps hero.fieldOfView populated for the actor
	// pump.
	Dungeon::observe();

	// The fog state is driven directly: only V is visible, so H is exactly
	// the "hidden floor above a visible wall" case. WallBlockingTilemap's
	// fogHidden() reads visited/mapped (heroFOV drives FogOfWar), so V is
	// marked both visible and visited, like a revealed cell.
	for (int i = 0; i < level->length(); ++i) {
		level->heroFOV[static_cast<size_t>(i)] = 0;
		level->visited[static_cast<size_t>(i)] = 0;
		level->mapped[static_cast<size_t>(i)] = 0;
	}
	level->heroFOV[static_cast<size_t>(kVisibleWall)] = 1;
	level->visited[static_cast<size_t>(kVisibleWall)] = 1;
	// fogHidden() also treats a wall as hidden while the cell below it is
	// unvisited, so the wall face below V is revealed too.
	level->visited[static_cast<size_t>(kVisibleWall + kWidth)] = 1;
	// A second revealed cell on open floor, for the CLEARED path.
	level->heroFOV[static_cast<size_t>(kVisibleFloor)] = 1;
	level->visited[static_cast<size_t>(kVisibleFloor)] = 1;

	Game game(&GameScene::createScene, 480, 320);
	game.create();
	game.setFrameDelta(1.0f / 60.0f);
	for (int frame = 0; frame < 40; ++frame) {
		game.render();
	}

	check(GameScene::scene != nullptr, "the GameScene boots");
	if (GameScene::scene == nullptr) {
		game.destroy();
		Dungeon::hero = nullptr;
		Dungeon::setHeroCharProvider(nullptr);
		Dungeon::level = nullptr;
		return finish();
	}
	GameScene* const active = GameScene::scene;

	// ------------------------------------------------ 1: the world scale
	checkEq(GameScene::TILE_PX, DungeonTilemap::SIZE,
	        "the world cell is DungeonTilemap::SIZE");
	checkEq(GameScene::TILE_PX, 16, "the world cell is 16 px");
	check(active->terrainTilemap() != nullptr &&
	          active->terrainTilemap()->scale.x == 1.0f &&
	          active->terrainTilemap()->scale.y == 1.0f,
	      "the terrain stack draws 1:1 at the world scale");
	checkEq(active->terrainTilemap() != nullptr
	            ? static_cast<int>(active->terrainTilemap()->widthScaled())
	            : -1,
	        DungeonTilemap::SIZE * kWidth, "the terrain layer spans the level");

	const PointF floorWorld = DungeonTilemap::tileToWorld(kOcclusionFloor);
	checkNear(floorWorld.x,
	          static_cast<float>(kOcclusionFloor % kWidth) * 16.0f,
	          "tileToWorld uses the 16 px cell");
	checkNear(floorWorld.y,
	          static_cast<float>(kOcclusionFloor / kWidth) * 16.0f,
	          "tileToWorld uses the 16 px cell (y)");

	// The hero sprite is placed on the same grid the tilemap draws.
	check(active->heroSprite() != nullptr, "the hero sprite exists");
	if (active->heroSprite() != nullptr && Dungeon::hero != nullptr) {
		const int heroCell = Dungeon::hero->pos;
		checkNear(active->heroSprite()->x +
		              active->heroSprite()->widthScaled() * 0.5f,
		          (static_cast<float>(heroCell % kWidth) + 0.5f) * 16.0f,
		          "the hero sprite is centred on its 16 px cell");
	}

	// FogOfWar draws 2 texels per cell at 8 px each; the scene must not
	// clobber that with the (now 1.0) tilemap scale.
	check(active->fogLayer() != nullptr, "the fog layer exists");
	checkNear(active->fogLayer() != nullptr ? active->fogLayer()->scale.x : -1.0f,
	          static_cast<float>(DungeonTilemap::SIZE) /
	              static_cast<float>(FogOfWar::PIX_PER_TILE),
	          "the fog mask keeps its own 16 px cell scale");

	// ---------------------------------- 2: the wired layers and their order
	check(active->raisedTerrainTilemap() != nullptr,
	      "the scene owns a RaisedTerrainTilemap");
	check(active->occlusionTilemap() != nullptr,
	      "the scene owns a WallOcclusionTilemap");
	check(active->wallBlockingTilemap() != nullptr,
	      "the scene owns a WallBlockingTilemap");

	Group* const terrain = active->terrain.get();
	const int iTerrain = indexOf(*terrain, active->terrainTilemap());
	const int iOcclusion =
	    indexOf(*terrain, static_cast<Gizmo*>(active->occlusionTilemap()));
	const int iFeatures =
	    indexOf(*terrain, active->terrainFeaturesTilemap());
	const int iRaised =
	    indexOf(*terrain, static_cast<Gizmo*>(active->raisedTerrainTilemap()));
	const int iWalls = indexOf(*terrain, active->wallsTilemap());
	const int iBlocking =
	    indexOf(*terrain, static_cast<Gizmo*>(active->wallBlockingTilemap()));
	check(iTerrain >= 0 && iOcclusion >= 0 && iFeatures >= 0 && iRaised >= 0 &&
	          iWalls >= 0 && iBlocking >= 0,
	      "every terrain layer is a child of the terrain group");
	check(iTerrain < iOcclusion && iOcclusion < iFeatures &&
	          iFeatures < iRaised && iRaised < iWalls && iWalls < iBlocking,
	      "the terrain layers keep Java's paint order");

	// Deterministic variance: no alternate visual is picked.
	const std::vector<int8_t> oldVariance = DungeonTileSheet::tileVariance;
	DungeonTileSheet::tileVariance.assign(
	    static_cast<size_t>(level->length()), 99);

	// ------------------------------------------- 3: wall blocking a cell
	GameScene::updateMap();
	WallBlockingTilemap* const blocking = active->wallBlockingTilemap();
	checkEq(blocking != nullptr ? blocking->visualAt(kHiddenFloor) : -999, 3,
	        "a hidden floor above a visible wall is BLOCK_BELOW");
	checkEq(blocking != nullptr ? blocking->visualAt(kVisibleWall) : -999, -1,
	        "a visible wall with open neighbours is BLOCK_NONE");
	checkEq(blocking != nullptr ? blocking->visualAt(kVisibleFloor) : -999,
	        -2, "a visible floor is CLEARED");
	checkEq(blocking != nullptr ? blocking->visualAt(0) : -999, -2,
	        "the top row is forced CLEARED");

	// updateFog(cell, radius) drives WallBlockingTilemap::updateArea.
	level->heroFOV[static_cast<size_t>(kVisibleWall)] = 0;
	level->visited[static_cast<size_t>(kVisibleWall)] = 0;
	GameScene::updateFog(kVisibleWall, 1);
	checkEq(blocking != nullptr ? blocking->visualAt(kHiddenFloor) : -999, -1,
	        "updateFog(cell, radius) recomputes the wall pocket");
	level->heroFOV[static_cast<size_t>(kVisibleWall)] = 1;
	level->visited[static_cast<size_t>(kVisibleWall)] = 1;
	GameScene::updateFog();
	checkEq(blocking != nullptr ? blocking->visualAt(kHiddenFloor) : -999, 3,
	        "updateFog() restores BLOCK_BELOW");

	// ------------------------------- 4: raised terrain over the plant
	GameScene::updateMap();
	checkEq(active->terrainFeaturesTilemap() != nullptr
	            ? active->terrainFeaturesTilemap()->visualAt(kPlantCell)
	            : -1,
	        8 + 7 * 16, "the features layer keeps the plant frame");
	checkEq(active->raisedTerrainTilemap() != nullptr
	            ? active->raisedTerrainTilemap()->visualAt(kPlantCell)
	            : -1,
	        0, "raised high grass draws over the plant (region 1, base)");

	Dungeon::depth = 6;
	GameScene::updateMap();
	checkEq(active->raisedTerrainTilemap() != nullptr
	            ? active->raisedTerrainTilemap()->visualAt(kPlantCell)
	            : -1,
	        8, "raised high grass follows the depth region offset");
	Dungeon::depth = 1;

	// skipCells suppresses a cell until the next constructor clears it.
	RaisedTerrainTilemap::skipCells.add(kPlantCell);
	GameScene::updateMap();
	checkEq(active->raisedTerrainTilemap() != nullptr
	            ? active->raisedTerrainTilemap()->visualAt(kPlantCell)
	            : -1,
	        -1, "skipCells suppresses the raised visual");
	RaisedTerrainTilemap::skipCells.clear();
	GameScene::updateMap();
	checkEq(active->raisedTerrainTilemap() != nullptr
	            ? active->raisedTerrainTilemap()->visualAt(kPlantCell)
	            : -1,
	        0, "clearing skipCells restores the raised visual");

	// GameScene::plantSeed drives TerrainFeaturesTilemap::growPlant (Java
	// :1404-1408): a plant added to the level after the scene booted shows up.
	const int kSeedCell = 8 * kWidth + 8;  // (8,8)
	level->plants.put(kSeedCell, spd::makeRef<Earthroot>());
	GameScene::plantSeed(kSeedCell);
	// growPlant runs Java's ScaleTweener grow animation (:185-202), so the
	// map cell is only updated by the tween's completion callback. Before the
	// tween finishes the features layer still holds the old (no-plant) visual.
	checkEq(active->terrainFeaturesTilemap() != nullptr
	            ? active->terrainFeaturesTilemap()->visualAt(kSeedCell)
	            : -2,
	        -1, "plantSeed defers the map update until the plant has grown");
	// Drive the tween's parent group for 15 frames at the test's 1/60 s frame
	// delta -- past the 0.2 s interval. Group::update() is the port's tween
	// pump (the emitter.update() convention in test_wave60_entity_tails).
	const float oldElapsed = Game::elapsed;
	Game::elapsed = 1.0f / 60.0f;
	for (int frame = 0; frame < 15; ++frame) {
		terrain->update();
	}
	Game::elapsed = oldElapsed;
	checkEq(active->terrainFeaturesTilemap() != nullptr
	            ? active->terrainFeaturesTilemap()->visualAt(kSeedCell)
	            : -1,
	        8 + 7 * 16, "plantSeed grows the plant on the features layer");

	// ------------------------------------------------- 5: occlusion
	checkEq(active->occlusionTilemap() != nullptr
	            ? active->occlusionTilemap()->visualAt(kOcclusionFloor)
	            : -1,
	        40, "the floor below a wall gets WALL_ABOVE");

	DungeonTileSheet::tileVariance = oldVariance;

	// ------------------------------------------------ 6: the branches
	game.destroy();
	check(GameScene::scene == nullptr, "destroy() clears GameScene::scene");
	check(!PixelScene::inGameScene, "destroy() clears inGameScene");

	{
		auto tex = spd::makeRef<Texture>(spd::makeRef<Bitmap>(64, 16, 0xFFFFFFFFu));

		// HallsBossLevel: the FIXME branch clears every cell.
		auto halls = spd::makeRef<TestLevel>(
		    "com.shatteredpixel.shatteredpixeldungeon.levels.HallsBossLevel");
		halls->setSize(7, 7);
		for (int i = 0; i < halls->length(); ++i) {
			halls->map[static_cast<size_t>(i)] = Terrain::EMPTY;
		}
		halls->cleanWalls();
		Dungeon::level = halls;
		WallBlockingTilemap wb(tex);
		bool allCleared = true;
		for (int i = 0; i < halls->length(); ++i) {
			if (wb.visualAt(i) != -2) allCleared = false;
		}
		check(allCleared, "HallsBossLevel clears every wall-blocking cell");
	}

	{
		auto tex = spd::makeRef<Texture>(spd::makeRef<Bitmap>(64, 16, 0xFFFFFFFFu));

		// A camera-facing wall whose three cells above are walls.
		auto layout = [](TestLevel& lvl) {
			lvl.setSize(7, 7);
			for (int i = 0; i < lvl.length(); ++i) {
				lvl.map[static_cast<size_t>(i)] = Terrain::EMPTY;
			}
			lvl.map[16] = Terrain::WALL;  // (2,2)
			lvl.map[17] = Terrain::WALL;  // (3,2)
			lvl.map[18] = Terrain::WALL;  // (4,2)
			lvl.map[24] = Terrain::WALL;  // (3,3): below is open at (3,4)
			lvl.cleanWalls();
		};

		auto plain = spd::makeRef<TestLevel>(
		    "com.shatteredpixel.shatteredpixeldungeon.levels.TestLevel");
		layout(*plain);
		Dungeon::level = plain;
		WallBlockingTilemap plainBlocking(tex);
		checkEq(plainBlocking.visualAt(24), -2,
		        "a wall enclosed above is CLEARED");

		plain->map[16] = Terrain::BOOKSHELF;
		plain->cleanWalls();
		WallBlockingTilemap shelfBlocking(tex);
		checkEq(shelfBlocking.visualAt(24), -1,
		        "a bookshelf above keeps BLOCK_NONE");

		auto mining = spd::makeRef<TestLevel>(
		    "com.shatteredpixel.shatteredpixeldungeon.levels.MiningLevel");
		layout(*mining);
		Dungeon::level = mining;
		WallBlockingTilemap miningBlocking(tex);
		checkEq(miningBlocking.visualAt(24), -1,
		        "MiningLevel keeps BLOCK_NONE (mineable walls)");
	}

	Dungeon::hero = nullptr;
	Dungeon::setHeroCharProvider(nullptr);
	Dungeon::level = nullptr;

	return finish();
}
