// Tests for the Tilemap / DungeonTilemap ports.
//
// WHAT THIS PINS
//  1. Tilemap::map() sizes the grid (mapWidth/mapHeight/size, visual bounds)
//     and image() returns a framed Image for renderable cells only.
//  2. A concrete Tilemap subclass draws its cells through Renderer in
//     row-major order: a 4x4 procedural texture sliced 2x2 lands as four solid
//     quadrants in the HAL framebuffer, and a -1 cell is skipped.
//  3. DungeonTilemap::map()/updateMap()/updateMapCell() keep the terrain map
//     and the visual data in sync (3x3 neighbour refresh).
//  4. screenToTile / tileToWorld / worldToTile round-trip, clamp to the level,
//     and wall-assist bumps a wall tap into the tile below.
//
// No gtest: plain checks and a nonzero exit.

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <vector>

#include "hal/hal.h"
#include "hal_stub.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTilemap.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/Scene.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/noosa/TextureFilm.h"
#include "game/com/watabou/noosa/Tilemap.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Dungeon;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::Level;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::Terrain;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::tiles::DungeonTilemap;
using spd::game::com::watabou::noosa::Bitmap;
using spd::game::com::watabou::noosa::Camera;
using spd::game::com::watabou::noosa::Game;
using spd::game::com::watabou::noosa::Image;
using spd::game::com::watabou::noosa::Scene;
using spd::game::com::watabou::noosa::Texture;
using spd::game::com::watabou::noosa::TextureFilm;
using spd::game::com::watabou::noosa::Tilemap;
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

void checkEqInt(int got, int want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %d, want %d)\n", what, got, want);
		++g_failures;
	}
}

void checkNear(float got, float want, const char* what) {
	++g_checks;
	if (std::fabs(got - want) > 1e-4f) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what,
		             static_cast<double>(got), static_cast<double>(want));
		++g_failures;
	}
}

uint16_t fbAt(int x, int y) {
	return hal_stub_fb()[y * HAL_DISPLAY_W + x];
}

// The smallest concrete Level: Level is abstract (build/createMobs/createItems).
class TestLevel : public Level {
public:
	const char* javaClassName() const override {
		return "com.shatteredpixel.shatteredpixeldungeon.levels.TestLevelTiles";
	}
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
};

// Exposes the protected Tilemap grid for the sizing checks.
class ProbeTilemap : public Tilemap {
public:
	using Tilemap::Tilemap;

	int mapWidthValue() const { return mapWidth; }
	int mapHeightValue() const { return mapHeight; }
	int sizeValue() const { return size; }
	int dataAt(int pos) const { return data[static_cast<size_t>(pos)]; }
	bool renders(int pos) { return needsRender(pos); }
};

// Concrete DungeonTilemap: the visual id is just the terrain id (enough to
// observe map/updateMap/updateMapCell wiring).
class ProbeDungeonTilemap : public DungeonTilemap {
public:
	explicit ProbeDungeonTilemap(const spd::Ref<Texture>& tex)
	    : DungeonTilemap(tex) {}

	int visualCalls = 0;
	int dataAt(int pos) const { return data[static_cast<size_t>(pos)]; }
	int tileCount() const { return size; }
	int gridWidth() const { return mapWidth; }

protected:
	int getTileVisual(int pos, int tile, bool flat) override {
		(void)pos;
		(void)flat;
		++visualCalls;
		return tile;
	}
};

class TileScene : public Scene {
public:
	spd::Ref<ProbeTilemap> tilemap;

	void create() override {
		Scene::create();

		// 4x4 procedural texture: a distinct solid colour per 2x2 quadrant.
		auto bmp = spd::makeRef<Bitmap>(4, 4);
		for (int y = 0; y < 4; y++) {
			for (int x = 0; x < 4; x++) {
				const bool right = x >= 2;
				const bool bottom = y >= 2;
				uint32_t color = 0xFFFF0000u;  // red
				if (right && !bottom) color = 0xFF00FF00u;  // green
				if (!right && bottom) color = 0xFF0000FFu;  // blue
				if (right && bottom) color = 0xFFFFFFFFu;   // white
				bmp->set(x, y, color);
			}
		}
		auto tex = spd::makeRef<Texture>(bmp);

		tilemap = spd::makeRef<ProbeTilemap>(tex, TextureFilm(tex, 2, 2));
		tilemap->map({0, 1, 2, 3}, 2);
		add(tilemap);
	}
};

spd::Ref<TileScene> g_scene;

spd::Ref<Scene> sceneFactory() {
	g_scene = spd::makeRef<TileScene>();
	return g_scene;
}

}  // namespace

int main() {
	// ---------------------------------------------------------------- 2/1
	hal_stub_reset_display();
	hal_stub_reset_input();
	int rc = hal_display_init(HAL_DISPLAY_W, HAL_DISPLAY_H);
	check(rc == HAL_OK, "display init");
	if (rc != HAL_OK) return 1;

	{
		Game game(sceneFactory, HAL_DISPLAY_W, HAL_DISPLAY_H);
		game.create();

		game.render();  // creates the scene at the end of the frame
		check(g_scene != nullptr, "scene created");
		if (g_scene == nullptr) return 1;

		game.render();  // draws the tilemap

		checkEqInt(g_scene->tilemap->mapWidthValue(), 2, "mapWidth");
		checkEqInt(g_scene->tilemap->mapHeightValue(), 2, "mapHeight");
		checkEqInt(g_scene->tilemap->sizeValue(), 4, "size");
		checkNear(g_scene->tilemap->width, 4.0f, "visual width = 2 cells");
		checkNear(g_scene->tilemap->height, 4.0f, "visual height = 2 cells");
		check(g_scene->tilemap->renders(0), "cell 0 renders");
		check(!g_scene->tilemap->renders(4), "cell past the grid is not rendered");

		// Row-major placement: id0 red (0,0), id1 green (2,0),
		// id2 blue (0,2), id3 white (2,2).
		checkEqInt(fbAt(0, 0), 0xF800, "tile 0 is red at (0,0)");
		checkEqInt(fbAt(2, 0), 0x07E0, "tile 1 is green at (2,0)");
		checkEqInt(fbAt(0, 2), 0x001F, "tile 2 is blue at (0,2)");
		checkEqInt(fbAt(2, 2), 0xFFFF, "tile 3 is white at (2,2)");
		checkEqInt(fbAt(4, 0), 0, "outside the tilemap is background");

		// image() mirrors Java: a framed Image per renderable cell, null for
		// a skipped one.
		{
			spd::Ref<Image> img = g_scene->tilemap->image(0, 0);
			check(img != nullptr, "image(0,0) exists");
			if (img != nullptr) {
				check(img->frame().left == 0.0f && img->frame().top == 0.0f &&
				          img->frame().right == 0.5f &&
				          img->frame().bottom == 0.5f,
				      "image(0,0) uses film frame 0");
				checkNear(img->width, 2.0f, "image(0,0) is one cell wide");
			}
		}

		// A -1 id is skipped by needsRender during the next draw.
		g_scene->tilemap->map({0, -1, 2, 3}, 2);
		check(g_scene->tilemap->hasPendingUpdate(), "map() dirties the grid");
		game.render();
		check(!g_scene->tilemap->hasPendingUpdate(),
		      "draw consumes the dirty rect");
		checkEqInt(fbAt(2, 0), 0, "a -1 cell is not drawn");
		checkEqInt(fbAt(0, 0), 0xF800, "neighbours still draw");
		check(g_scene->tilemap->image(1, 0) == nullptr,
		      "image() returns null for a -1 cell");

		game.destroy();
	}

	// ---------------------------------------------------------------- 3/4
	const spd::Ref<Level> oldLevel = Dungeon::level;
	const int32_t oldDepth = Dungeon::depth;

	auto level = spd::makeRef<TestLevel>();
	level->setSize(7, 7);
	for (int i = 0; i < level->length(); i++) {
		level->map[static_cast<size_t>(i)] = Terrain::EMPTY;
	}
	Dungeon::level = level;
	Dungeon::depth = 1;

	std::vector<int> cells(level->map.begin(), level->map.end());

	// 16x16 solid texture, 16x16 film frames: one frame per cell.
	auto tileBmp = spd::makeRef<Bitmap>(16, 16, 0xFFFFFFFFu);
	auto tileTex = spd::makeRef<Texture>(tileBmp);

	ProbeDungeonTilemap tiles(tileTex);
	Camera cam(0, 0, 480, 320, 1.0f);
	tiles.camera_ = &cam;

	tiles.map(cells, 7);
	checkEqInt(tiles.gridWidth(), 7, "DungeonTilemap keeps the column count");
	checkEqInt(tiles.tileCount(), 49, "DungeonTilemap sizes the visual grid");
	checkEqInt(tiles.dataAt(24), Terrain::EMPTY, "updateMap resolved a floor");

	// Round-trip for several cells: tile origin + half a tile lands back on
	// the same cell.
	{
		const int cells[] = {0, 10, 24, 48};
		for (const int cell : cells) {
			const PointF world = DungeonTilemap::tileToWorld(cell);
			const int back = tiles.screenToTile(
			    static_cast<int>(world.x) + DungeonTilemap::SIZE / 2,
			    static_cast<int>(world.y) + DungeonTilemap::SIZE / 2);
			checkEqInt(back, cell, "screenToTile(tileToWorld(cell)) round-trip");
		}
	}
	checkEqInt(tiles.screenToTile(-100, -100), 0, "screenToTile clamps low");
	checkEqInt(tiles.screenToTile(10000, 10000), 48, "screenToTile clamps high");
	checkEqInt(DungeonTilemap::worldToTile(56, 56, 7), 24,
	           "worldToTile maps pixels to a cell");

	{
		const PointF center = DungeonTilemap::tileCenterToWorld(24);
		checkNear(center.x, 56.0f, "tileCenterToWorld x");
		checkNear(center.y, 56.0f, "tileCenterToWorld y");
		const PointF raised = DungeonTilemap::raisedTileCenterToWorld(24);
		checkNear(raised.x, 56.0f, "raisedTileCenterToWorld x");
		checkNear(raised.y, 49.6f, "raisedTileCenterToWorld y");
	}

	// 3x3 neighbour refresh: make the centre a wall and re-run the map so the
	// internal copy matches, then one updateMapCell touches 9 cells.
	level->map[24] = Terrain::WALL;
	cells.assign(level->map.begin(), level->map.end());
	tiles.map(cells, 7);
	const int before = tiles.visualCalls;
	tiles.updateMapCell(24);
	check(tiles.visualCalls - before >= 9, "updateMapCell refreshes 3x3");
	checkEqInt(tiles.dataAt(24), Terrain::WALL, "centre visual is the wall");
	checkEqInt(tiles.dataAt(23), Terrain::EMPTY, "left neighbour refreshed");

	// Wall assist: tapping the bottom quarter of a wall bumps to the tile
	// below it (which is not a wall).
	checkEqInt(tiles.screenToTile(56, 60), 24, "without assist the wall wins");
	checkEqInt(tiles.screenToTile(56, 60, true), 31, "wall assist bumps down");

	check(tiles.overlapsPoint(1, 1), "overlapsPoint is always true");
	check(tiles.overlapsScreenPoint(1, 1),
	      "overlapsScreenPoint is always true");

	Dungeon::level = oldLevel;
	Dungeon::depth = oldDepth;

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("tilemap: all %d checks passed\n", g_checks);
	return 0;
}
