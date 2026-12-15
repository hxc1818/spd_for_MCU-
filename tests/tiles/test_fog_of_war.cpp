// Tests for the FogOfWar port.
//
// WHAT THIS PINS
//  1. Texture geometry: a 3x3 map is 6x6 fog pixels, rounded up to an 8x8
//     power-of-two texture, drawn at scale 8 (DungeonTilemap.SIZE / 2).
//  2. The constructor starts fully opaque black and queues one full update.
//  3. updateFog/draw fills per-cell 2x2 blocks: visible transparent,
//     visited/mapped partially dark, unknown opaque; a non-discoverable cell
//     stays dark even when visited.
//  4. The brightnessProvider seam switches the visited/mapped shades exactly
//     like SPDSettings.brightness() (default 0).
//  5. updateFog(cell, radius) clamps to the map and coalesces rects.
//
// No gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/FogOfWar.h"
#include "game/com/watabou/utils/Rect.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Dungeon;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::Level;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::Terrain;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::tiles::FogOfWar;
using spd::game::com::watabou::utils::Rect;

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

void checkEqU32(uint32_t got, uint32_t want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got 0x%08X, want 0x%08X)\n", what,
		             static_cast<unsigned>(got), static_cast<unsigned>(want));
		++g_failures;
	}
}

void checkNear(float got, float want, const char* what) {
	++g_checks;
	if (got - want > 1e-4f || want - got > 1e-4f) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what,
		             static_cast<double>(got), static_cast<double>(want));
		++g_failures;
	}
}

int brightnessOne() { return 1; }
int brightnessMinusTwo() { return -2; }

// The smallest concrete Level: Level is abstract (build/createMobs/createItems).
class TestLevel : public Level {
public:
	const char* javaClassName() const override {
		return "com.shatteredpixel.shatteredpixeldungeon.levels.TestLevelFog";
	}
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
};

}  // namespace

int main() {
	const spd::Ref<Level> oldLevel = Dungeon::level;
	const int32_t oldDepth = Dungeon::depth;

	auto level = spd::makeRef<TestLevel>();
	level->setSize(3, 3);
	for (int i = 0; i < level->length(); i++) {
		level->map[static_cast<size_t>(i)] = Terrain::EMPTY;
	}
	level->discoverable.assign(static_cast<size_t>(level->length()), 1);
	level->visited.assign(static_cast<size_t>(level->length()), 0);
	level->mapped.assign(static_cast<size_t>(level->length()), 0);
	level->heroFOV.assign(static_cast<size_t>(level->length()), 0);

	Dungeon::level = level;
	Dungeon::depth = 1;

	FogOfWar fog(3, 3);

	// ---------------------------------------------------------------- 1
	checkEqInt(fog.mapWidth(), 3, "mapWidth");
	checkEqInt(fog.mapHeight(), 3, "mapHeight");
	checkEqInt(fog.mapLength(), 9, "mapLength");
	checkEqInt(fog.pixelWidth(), 6, "2 fog pixels per cell, width");
	checkEqInt(fog.pixelHeight(), 6, "2 fog pixels per cell, height");
	checkEqInt(fog.textureWidth(), 8, "6 rounds up to a power of two (w)");
	checkEqInt(fog.textureHeight(), 8, "6 rounds up to a power of two (h)");
	check(fog.texture != nullptr, "the fog texture exists");
	if (fog.texture == nullptr) return 1;
	checkEqInt(fog.texture->bitmap().width(), 8, "texture bitmap width");
	checkEqInt(fog.texture->bitmap().height(), 8, "texture bitmap height");
	checkNear(fog.scale.x, 8.0f, "scale = SIZE / PIX_PER_TILE");
	checkNear(fog.scale.y, 8.0f, "scale y");
	checkNear(fog.widthScaled(), 64.0f, "drawn width = 8 * 8");

	// ---------------------------------------------------------------- 2
	checkEqU32(fog.texture->bitmap().get(0, 0), 0xFF000000u,
	           "initially opaque black (0,0)");
	checkEqU32(fog.texture->bitmap().get(7, 7), 0xFF000000u,
	           "initially opaque black (7,7)");
	checkEqInt(fog.pendingUpdates(), 1, "constructor queues one update");
	{
		const Rect& r = fog.pendingUpdateRects()[0];
		checkEqInt(r.left, 0, "queued update left");
		checkEqInt(r.top, 0, "queued update top");
		checkEqInt(r.right, 3, "queued update right");
		checkEqInt(r.bottom, 3, "queued update bottom");
	}

	// ---------------------------------------------------------------- 3
	// cell 0 visible, 1 visited, 2 mapped, 3 unknown (discoverable),
	// 5 visited but NOT discoverable.
	level->heroFOV[0] = 1;
	level->visited[1] = 1;
	level->mapped[2] = 1;
	level->visited[5] = 1;
	level->discoverable[5] = 0;

	FogOfWar::brightnessProvider = nullptr;  // the Java default, 0
	fog.draw();  // updates the texture, then Image::draw has no camera

	checkEqInt(fog.pendingUpdates(), 0, "draw consumes the queued updates");
	checkEqU32(fog.texture->bitmap().get(0, 0), 0x00000000u,
	           "visible cell is transparent (0,0)");
	checkEqU32(fog.texture->bitmap().get(1, 1), 0x00000000u,
	           "visible cell is transparent (1,1)");
	checkEqU32(fog.texture->bitmap().get(2, 0), 0x99000000u,
	           "visited cell at brightness 0");
	checkEqU32(fog.texture->bitmap().get(4, 0), 0x99193366u,
	           "mapped cell at brightness 0");
	checkEqU32(fog.texture->bitmap().get(6, 0), 0xFF000000u,
	           "unknown cell is opaque");
	checkEqU32(fog.texture->bitmap().get(2, 2), 0xFF000000u,
	           "non-discoverable cell stays dark");

	// ---------------------------------------------------------------- 4
	FogOfWar::brightnessProvider = brightnessOne;
	fog.updateFog();
	fog.draw();
	checkEqU32(fog.texture->bitmap().get(2, 0), 0x77000000u,
	           "brightness +1 lightens visited");
	checkEqU32(fog.texture->bitmap().get(4, 0), 0x77193388u,
	           "brightness +1 lightens mapped");
	checkEqU32(fog.texture->bitmap().get(0, 0), 0x00000000u,
	           "visible stays transparent at +1");

	FogOfWar::brightnessProvider = brightnessMinusTwo;
	fog.updateFog();
	fog.draw();
	checkEqU32(fog.texture->bitmap().get(2, 0), 0x99000000u,
	           "negative brightness restores the dark visited shade");
	checkEqU32(fog.texture->bitmap().get(4, 0), 0x99193366u,
	           "negative brightness restores the dark mapped shade");

	FogOfWar::brightnessProvider = nullptr;

	// ---------------------------------------------------------------- 5
	fog.updateFog(0, 5);  // heavily out of bounds -> clamped to the map
	checkEqInt(fog.pendingUpdates(), 1, "radius update is one rect");
	{
		const Rect& r = fog.pendingUpdateRects()[0];
		checkEqInt(r.left, 0, "radius update clamped left");
		checkEqInt(r.top, 0, "radius update clamped top");
		checkEqInt(r.right, 3, "radius update clamped right");
		checkEqInt(r.bottom, 3, "radius update clamped bottom");
	}
	fog.updateFog(1, 0);  // intersects the queued rect -> coalesced
	checkEqInt(fog.pendingUpdates(), 1, "intersecting update coalesces");
	fog.updateFogArea(10, 10, 2, 2);  // disjoint -> a second rect
	checkEqInt(fog.pendingUpdates(), 2, "disjoint update is appended");
	fog.updateFog();  // reset to the full map
	checkEqInt(fog.pendingUpdates(), 1, "updateFog() resets the queue");

	// The TextureCache seam: destroy() removes this texture, so the next fog
	// of the same size builds a fresh one.
	{
		spd::Ref<spd::game::com::watabou::noosa::Texture> oldTexture =
		    fog.texture;
		fog.destroy();
		FogOfWar fog2(3, 3);
		check(fog2.texture != oldTexture,
		      "destroy() removed the cached fog texture");
		fog2.destroy();
	}

	Dungeon::level = oldLevel;
	Dungeon::depth = oldDepth;

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("fog_of_war: all %d checks passed\n", g_checks);
	return 0;
}
