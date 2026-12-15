// Tests for the CustomTilemap port.
//
// WHAT THIS PINS
//  1. Field defaults (tileX/tileY 0, tileW/tileH 1) and the pos()/setRect()
//     overloads, including the cell <-> (x, y) conversion through a Level.
//  2. mapSimpleImage(): row-major slicing of a texture region into tile ids.
//  3. create(): the Tilemap visual is placed at (tileX*SIZE, tileY*SIZE), its
//     map() call runs updateAll, and updateMapCell() forwards only cells that
//     fall inside the tilemap's rectangle to updateCell.
//  4. image()/allowWater(): null before create, per-cell after map.
//  5. name()/desc() default to Java's null.
//  6. The Bundlable pair round-trips tileX/tileY/tileW/tileH under Java's keys.
//
// No gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <vector>

#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/CustomTilemap.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/noosa/Tilemap.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Dungeon;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::Level;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::tiles::CustomTilemap;
using spd::game::com::watabou::noosa::Bitmap;
using spd::game::com::watabou::noosa::Image;
using spd::game::com::watabou::noosa::Texture;
using spd::game::com::watabou::noosa::Tilemap;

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
		return "com.shatteredpixel.shatteredpixeldungeon.levels.TestLevelCustom";
	}
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
};

class TestCustomTilemap : public CustomTilemap {
public:
	explicit TestCustomTilemap(const spd::Ref<Texture>& tex) { texture = tex; }

	const char* javaClassName() const override {
		return "com.shatteredpixel.shatteredpixeldungeon.tiles.TestCustomTilemap";
	}

	std::vector<int> simpleImage(int txX, int txY, int texW) {
		return mapSimpleImage(txX, txY, texW);
	}

	int updateCellCalls = 0;
	int updateAllCalls = 0;
	int lastCell = -1;
	int trueCell = -1;

protected:
	bool updateCell(int cell, std::vector<int>& data) override {
		++updateCellCalls;
		lastCell = cell;
		(void)data;
		return cell == trueCell;
	}

	void updateAll(std::vector<int>& data) override {
		++updateAllCalls;
		(void)data;
	}
};

}  // namespace

int main() {
	const spd::Ref<Level> oldLevel = Dungeon::level;

	auto level = spd::makeRef<TestLevel>();
	level->setSize(7, 7);
	Dungeon::level = level;

	// 32x32 texture sliced into 16x16 cells: frames 0..3 exist.
	auto bmp = spd::makeRef<Bitmap>(32, 32, 0xFFFFFFFFu);
	auto tex = spd::makeRef<Texture>(bmp);

	TestCustomTilemap custom(tex);

	// ------------------------------------------------------------ defaults/pos
	checkEqInt(custom.tileX, 0, "default tileX");
	checkEqInt(custom.tileY, 0, "default tileY");
	checkEqInt(custom.tileW, 1, "default tileW");
	checkEqInt(custom.tileH, 1, "default tileH");
	check(custom.name(0, 0) == nullptr, "name() defaults to null");
	check(custom.desc(0, 0) == nullptr, "desc() defaults to null");
	check(custom.image(0, 0) == nullptr, "image() is null before create");
	check(custom.allowWater(0, 0), "allowWater() is true before create");

	custom.pos(24);
	checkEqInt(custom.tileX, 3, "pos(cell) x");
	checkEqInt(custom.tileY, 3, "pos(cell) y");

	custom.pos(10, *level);
	checkEqInt(custom.tileX, 3, "pos(cell, level) x");
	checkEqInt(custom.tileY, 1, "pos(cell, level) y");

	custom.pos(2, 5);
	checkEqInt(custom.tileX, 2, "pos(x, y) x");
	checkEqInt(custom.tileY, 5, "pos(x, y) y");

	// setRect(topLeft, bottomRight) on the 7-wide level.
	custom.setRect(24, 48);
	checkEqInt(custom.tileX, 3, "setRect(corners) x");
	checkEqInt(custom.tileY, 3, "setRect(corners) y");
	checkEqInt(custom.tileW, 3, "setRect(corners) w");
	checkEqInt(custom.tileH, 3, "setRect(corners) h");

	custom.setRect(1, 2, 3, 2);
	checkEqInt(custom.tileX, 1, "setRect(x,y,w,h) x");
	checkEqInt(custom.tileY, 2, "setRect(x,y,w,h) y");
	checkEqInt(custom.tileW, 3, "setRect(x,y,w,h) w");
	checkEqInt(custom.tileH, 2, "setRect(x,y,w,h) h");

	// ------------------------------------------------------- mapSimpleImage
	// 3x2 tiles starting at texture tile (1, 0) in a 64px (4 tile) wide sheet.
	{
		const std::vector<int> ids = custom.simpleImage(1, 0, 64);
		checkEqInt(static_cast<int>(ids.size()), 6, "mapSimpleImage size");
		const int want[] = {1, 2, 3, 5, 6, 7};
		bool same = ids.size() == 6;
		for (size_t i = 0; same && i < ids.size(); i++) {
			same = ids[i] == want[i];
		}
		check(same, "mapSimpleImage row-major ids");
	}

	// -------------------------------------------------------------- create
	custom.setRect(2, 1, 2, 2);
	const spd::Ref<Tilemap> firstVis = custom.create();
	check(firstVis != nullptr, "create() returns the visual");
	checkEqInt(static_cast<int>(firstVis->x), 32, "visual x = tileX*SIZE");
	checkEqInt(static_cast<int>(firstVis->y), 16, "visual y = tileY*SIZE");

	// A second create() kills and replaces the previous visual, like Java.
	const spd::Ref<Tilemap> vis = custom.create();
	check(!firstVis->alive, "create() kills the previous visual");
	check(vis->alive, "create() returns a live visual");

	// map() runs updateAll() through the nested visual.
	checkEqInt(custom.updateAllCalls, 0, "updateAll not called before map");
	vis->map({0, 1, 2, 3}, 2);
	checkEqInt(custom.updateAllCalls, 1, "map() calls updateAll once");

	// updateMapCell() forwards only cells inside the 2x2 rectangle at (2,1).
	custom.updateCellCalls = 0;
	vis->updateMapCell(9);   // (2,1) -> inside
	checkEqInt(custom.updateCellCalls, 1, "updateMapCell inside rect");
	checkEqInt(custom.lastCell, 9, "updateMapCell passes the cell");
	vis->updateMapCell(17);  // (3,2) -> inside
	checkEqInt(custom.updateCellCalls, 2, "updateMapCell second inside cell");
	vis->updateMapCell(10);  // (3,1) -> x ok, y ok -> inside
	checkEqInt(custom.updateCellCalls, 3, "updateMapCell third inside cell");
	vis->updateMapCell(15);  // (1,2) -> x outside
	vis->updateMapCell(8);   // (1,1) -> x outside
	vis->updateMapCell(23);  // (2,3) -> y outside
	checkEqInt(custom.updateCellCalls, 3, "updateMapCell ignores outside cells");

	// A true return from updateCell triggers the whole-map update; no crash.
	custom.trueCell = 17;
	vis->updateMapCell(17);

	// -------------------------------------------------------- image/allowWater
	check(custom.image(0, 0) != nullptr, "image(0,0) after map");
	check(custom.image(1, 1) != nullptr, "image(1,1) after map");
	check(custom.image(5, 0) == nullptr, "image() past the grid is null");
	check(!custom.allowWater(0, 0), "allowWater false where an image exists");
	check(custom.allowWater(5, 0), "allowWater true where image is null");

	// --------------------------------------------------------------- Bundle
	{
		custom.setRect(2, 3, 4, 5);
		spd::Bundle bundle;
		custom.storeInBundle(bundle);
		check(bundle.contains("tileX"), "bundle has tileX");
		check(bundle.contains("tileY"), "bundle has tileY");
		check(bundle.contains("tileW"), "bundle has tileW");
		check(bundle.contains("tileH"), "bundle has tileH");

		TestCustomTilemap restored(tex);
		restored.restoreFromBundle(bundle);
		checkEqInt(restored.tileX, 2, "bundle round-trip tileX");
		checkEqInt(restored.tileY, 3, "bundle round-trip tileY");
		checkEqInt(restored.tileW, 4, "bundle round-trip tileW");
		checkEqInt(restored.tileH, 5, "bundle round-trip tileH");
	}

	Dungeon::level = oldLevel;

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("custom_tilemap: all %d checks passed\n", g_checks);
	return 0;
}
