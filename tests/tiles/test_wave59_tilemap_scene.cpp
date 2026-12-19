// Tests for Wave 59 lane A: the real tilemap stack in GameScene.
//
// WHAT THIS PINS
//  1. GameScene boots the real terrain layers -- DungeonTerrainTilemap,
//     TerrainFeaturesTilemap and DungeonWallsTilemap -- as live members of
//     the terrain group (the placeholder Image is gone), scaled into the
//     port's TILE_PX world, and DungeonTerrainTilemap::instance points at the
//     scene's layer (WndInfoCell reads it).
//  2. A floor cell resolves to DungeonTileSheet::FLOOR and an interior wall to
//     DungeonTileSheet::RAISED_WALL with both sides open.
//  3. The walls layer draws its overhang on the cell above a wall.
//  4. The features overlay resolves a planted cell to the plant's frame and
//     its static tile() helper returns a drawable image.
//  5. updateMap(cell) re-syncs the layers from Level::map (the port's
//     DungeonTilemap holds a copy) and redraws the cell.
//  6. FogOfWar hides and reveals: visible -> transparent, visited/mapped ->
//     their shades, unknown -> opaque.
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
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTerrainTilemap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTileSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonWallsTilemap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/FogOfWar.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/TerrainFeaturesTilemap.h"
#include "game/com/watabou/noosa/Game.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Dungeon;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::Char;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::hero::Hero;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::Level;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::Terrain;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::plants::Earthroot;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::GameScene;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::PixelScene;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::tiles::
    DungeonTerrainTilemap;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::tiles::
    DungeonTilemap;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::tiles::
    DungeonTileSheet;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::tiles::
    FogOfWar;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::tiles::
    TerrainFeaturesTilemap;
using spd::game::com::watabou::noosa::Game;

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

void checkEqU32(uint32_t got, uint32_t want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got 0x%08X, want 0x%08X)\n", what,
		             static_cast<unsigned>(got), static_cast<unsigned>(want));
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
// createItems).
class TestLevel : public Level {
public:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
	const char* javaClassName() const override {
		return "com.shatteredpixel.shatteredpixeldungeon.levels."
		       "TestLevelTilemap";
	}
};

int finish() {
	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave59 tilemap scene: all %d checks passed\n", g_checks);
	return 0;
}

}  // namespace

int main() {
	hal_stub_reset_display();
	hal_stub_reset_input();
	hal_display_init(480, 320);

	// ---------------------------------------------------------- the level
	// 10x10: solid border, open interior, one interior wall at (3,2) and an
	// Earthroot planted at (6,6).
	const int kWidth = 10;
	const int kWallCell = 2 * kWidth + 3;    // (3,2)
	const int kAboveWall = 1 * kWidth + 3;   // (3,1): the wall's overhang
	const int kFloorCell = 5 * kWidth + 5;   // (5,5)
	const int kPlantCell = 6 * kWidth + 6;   // (6,6)
	const int kFogCell = 4 * kWidth + 4;     // (4,4)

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
	level->plants.put(kPlantCell, spd::makeRef<Earthroot>());
	level->buildFlagMaps();
	level->cleanWalls();

	Dungeon::level = level;
	Dungeon::hero = spd::makeRef<Hero>();
	Dungeon::hero->pos = 4 * kWidth + 5;
	Dungeon::setHeroCharProvider(&heroAsChar);
	Dungeon::depth = 1;

	// Java's switchLevel observes before the GameScene boots.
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
		Dungeon::hero = nullptr;
		Dungeon::setHeroCharProvider(nullptr);
		Dungeon::level = nullptr;
		return finish();
	}
	GameScene* const active = GameScene::scene;

	// ------------------------------------- 1: the real terrain stack
	check(active->terrainTilemap() != nullptr,
	      "the scene owns a DungeonTerrainTilemap");
	check(active->terrainFeaturesTilemap() != nullptr,
	      "the scene owns a TerrainFeaturesTilemap");
	check(active->wallsTilemap() != nullptr,
	      "the scene owns a DungeonWallsTilemap");
	check(active->fogLayer() != nullptr, "the scene owns a FogOfWar");

	check(DungeonTerrainTilemap::instance == active->terrainTilemap(),
	      "the scene's terrain layer is the static instance");
	check(active->terrainTilemap() != nullptr &&
	          active->terrainTilemap()->visible,
	      "the terrain layer is visible (no placeholder Image)");
	check(active->terrainTilemap() != nullptr &&
	          active->terrainTilemap()->parent == active->terrain.get(),
	      "the terrain layer is in the terrain group");
	check(active->terrainFeaturesTilemap() != nullptr &&
	          active->terrainFeaturesTilemap()->parent ==
	              active->terrain.get(),
	      "the features overlay is in the terrain group");
	check(active->wallsTilemap() != nullptr &&
	          active->wallsTilemap()->parent == active->terrain.get(),
	      "the walls layer is in the terrain group");

	// The world is TILE_PX per cell; the 16px layers are scaled into it
	// (1:1 while TILE_PX == DungeonTilemap::SIZE).
	checkEq(active->terrainTilemap() != nullptr
	            ? static_cast<int>(active->terrainTilemap()->widthScaled())
	            : -1,
	        GameScene::TILE_PX * kWidth, "the terrain layer is TILE_PX scaled");
	check(active->fogLayer() != nullptr &&
	          active->fogLayer()->scale.x ==
	              static_cast<float>(DungeonTilemap::SIZE) /
	                  static_cast<float>(FogOfWar::PIX_PER_TILE),
	      "the fog mask keeps its own 16px-cell world scale");

	// The cell selector targets the real terrain layer, like Java.
	check(active->cellSelector() != nullptr,
	      "the cell selector exists");
	check(active->cellSelector() != nullptr &&
	          active->cellSelector()->target ==
	              static_cast<spd::game::com::watabou::noosa::Visual*>(
	                  active->terrainTilemap()),
	      "the selector wraps the real terrain layer");

	// ---------------------------------- 2-4: resolved visual ids
	// Deterministic variance: no alternate visual is picked.
	const std::vector<int8_t> oldVariance = DungeonTileSheet::tileVariance;
	DungeonTileSheet::tileVariance.assign(static_cast<size_t>(level->length()),
	                                      99);

	// Re-read the map after the pin above changed nothing else.
	GameScene::updateMap();

	checkEq(active->terrainTilemap() != nullptr
	            ? active->terrainTilemap()->visualAt(kFloorCell)
	            : -1,
	        DungeonTileSheet::FLOOR, "a floor cell resolves to FLOOR");
	checkEq(active->terrainTilemap() != nullptr
	            ? active->terrainTilemap()->visualAt(kWallCell)
	            : -1,
	        DungeonTileSheet::RAISED_WALL + 3,
	        "an interior wall resolves to RAISED_WALL with both sides open");

	// The walls layer draws the overhang on the cell above the wall.
	checkEq(active->wallsTilemap() != nullptr
	            ? active->wallsTilemap()->visualAt(kAboveWall)
	            : -1,
	        DungeonTileSheet::WALL_OVERHANG + 3,
	        "the walls layer overhangs the wall");

	// The features overlay draws the planted Earthroot (image 8, row 7).
	checkEq(active->terrainFeaturesTilemap() != nullptr
	            ? active->terrainFeaturesTilemap()->visualAt(kPlantCell)
	            : -1,
	        8 + 7 * 16, "the features overlay resolves the plant frame");
	check(TerrainFeaturesTilemap::tile(kPlantCell, Terrain::EMPTY) != nullptr,
	      "the features tile() helper returns the plant image");

	// --------------------------------------- 5: per-cell map updates
	level->map[static_cast<size_t>(kFloorCell)] = Terrain::WATER;
	GameScene::updateMap(kFloorCell);
	// All four neighbours are stitcheable floor -> WATER + 1 + 2 + 4 + 8.
	checkEq(active->terrainTilemap() != nullptr
	            ? active->terrainTilemap()->visualAt(kFloorCell)
	            : -1,
	        DungeonTileSheet::WATER + 15,
	        "updateMap(cell) re-syncs and redraws the cell from Level::map");

	// ------------------------------------- 6: fog hides and reveals
	FogOfWar* const fog = active->fogLayer().get();
	if (fog != nullptr) {
		const int fx = (kFogCell % kWidth) * FogOfWar::PIX_PER_TILE;
		const int fy = (kFogCell / kWidth) * FogOfWar::PIX_PER_TILE;

		level->heroFOV[static_cast<size_t>(kFogCell)] = 1;
		level->visited[static_cast<size_t>(kFogCell)] = 0;
		level->mapped[static_cast<size_t>(kFogCell)] = 0;
		GameScene::updateFog();
		game.render();
		checkEqU32(fog->texture->bitmap().get(fx, fy), 0x00000000u,
		           "a visible cell is transparent");

		level->heroFOV[static_cast<size_t>(kFogCell)] = 0;
		level->visited[static_cast<size_t>(kFogCell)] = 1;
		GameScene::updateFog();
		game.render();
		checkEqU32(fog->texture->bitmap().get(fx, fy), 0x99000000u,
		           "a visited cell is shaded");

		level->visited[static_cast<size_t>(kFogCell)] = 0;
		level->mapped[static_cast<size_t>(kFogCell)] = 1;
		GameScene::updateFog();
		game.render();
		checkEqU32(fog->texture->bitmap().get(fx, fy), 0x99193366u,
		           "a mapped cell has the mapped shade");

		level->mapped[static_cast<size_t>(kFogCell)] = 0;
		GameScene::updateFog();
		game.render();
		checkEqU32(fog->texture->bitmap().get(fx, fy), 0xFF000000u,
		           "an unknown cell is opaque");
	}

	DungeonTileSheet::tileVariance = oldVariance;

	// ------------------------------------------------------- 7: teardown
	game.destroy();
	check(GameScene::scene == nullptr, "destroy() clears GameScene::scene");
	check(!PixelScene::inGameScene, "destroy() clears inGameScene");
	check(DungeonTerrainTilemap::instance == nullptr,
	      "destroy() unregisters the static terrain instance");

	Dungeon::hero = nullptr;
	Dungeon::setHeroCharProvider(nullptr);
	Dungeon::level = nullptr;

	return finish();
}
