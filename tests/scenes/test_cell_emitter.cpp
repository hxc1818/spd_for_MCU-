// Tests for the effects CellEmitter port.
//
// WHAT THIS PINS
//  1. get()/floor()/center()/bottom() position the emitter at the world
//     coordinates of a known cell (DungeonTilemap.tileToWorld + the Java
//     window maths).
//  2. Emitters are attached to the scene's effects group and each kind pools
//     separately: a killed emitter is revived by the next request of the same
//     kind, never by the other kind.
//  3. With no active GameScene the helpers return nullptr instead of
//     dereferencing a null scene.

#include <cstdio>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/CellEmitter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTilemap.h"
#include "game/com/watabou/noosa/Group.h"
#include "game/com/watabou/noosa/particles/Emitter.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Dungeon;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::effects::CellEmitter;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::Level;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::GameScene;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::tiles::DungeonTilemap;
using spd::game::com::watabou::noosa::Group;
using spd::game::com::watabou::noosa::particles::Emitter;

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

void checkNear(float got, float want, const char* what) {
	++g_checks;
	const float diff = got - want;
	const float dist = diff < 0.0f ? -diff : diff;
	if (dist > 1e-4f) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what,
		             static_cast<double>(got), static_cast<double>(want));
		++g_failures;
	}
}

// The smallest concrete Level: Level is abstract (build/createMobs/
// createItems), so the tile conversion needs its own subclass.
class TestLevel : public Level {
public:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
	const char* javaClassName() const override {
		return "com.shatteredpixel.shatteredpixeldungeon.levels.TestLevel";
	}
};

// A GameScene with just the pieces CellEmitter touches: the static scene
// pointer, an effects group, and a 10x10 level for tileToWorld.
struct Fixture {
	spd::Ref<TestLevel> level;
	spd::Ref<GameScene> scene;

	Fixture() {
		level = spd::makeRef<TestLevel>();
		level->setSize(10, 10);
		Dungeon::level = level;

		scene = spd::makeRef<GameScene>();
		scene->effects = spd::makeRef<Group>();
		GameScene::scene = scene.get();
	}

	~Fixture() {
		GameScene::scene = nullptr;
		Dungeon::level = nullptr;
	}
};

}  // namespace

int main() {
	// Cell 23 on a 10-wide map is (3, 2) -> world (48, 32), tile size 16.
	const int cell = 23;
	const float worldX = 3.0f * DungeonTilemap::SIZE;
	const float worldY = 2.0f * DungeonTilemap::SIZE;
	const float tile = static_cast<float>(DungeonTilemap::SIZE);

	{
		Fixture f;

		// ------------------------------------------------------- get/floor
		Emitter* fromGet = CellEmitter::get(cell);
		check(fromGet != nullptr, "get() returns an emitter");
		if (fromGet != nullptr) {
			checkNear(fromGet->x, worldX, "get() x");
			checkNear(fromGet->y, worldY, "get() y");
			checkNear(fromGet->width, tile, "get() width");
			checkNear(fromGet->height, tile, "get() height");
			check(f.scene->effects->indexOf(fromGet) >= 0,
			      "get() attaches the emitter to effects");
		}

		Emitter* fromFloor = CellEmitter::floor(cell);
		check(fromFloor != nullptr, "floor() returns an emitter");
		if (fromFloor != nullptr) {
			checkNear(fromFloor->x, worldX, "floor() x");
			checkNear(fromFloor->y, worldY, "floor() y");
			checkNear(fromFloor->width, tile, "floor() width");
			checkNear(fromFloor->height, tile, "floor() height");
			check(f.scene->effects->indexOf(fromFloor) >= 0,
			      "floor() attaches the emitter to effects");
		}
		check(fromFloor != fromGet, "floor() has its own pool");

		// ---------------------------------------------------- center/bottom
		Emitter* centered = CellEmitter::center(cell);
		check(centered != nullptr, "center() returns an emitter");
		if (centered != nullptr) {
			checkNear(centered->x, worldX + tile / 2.0f, "center() x");
			checkNear(centered->y, worldY + tile / 2.0f, "center() y");
			checkNear(centered->width, 0.0f, "center() width");
			checkNear(centered->height, 0.0f, "center() height");
		}

		Emitter* atBottom = CellEmitter::bottom(cell);
		check(atBottom != nullptr, "bottom() returns an emitter");
		if (atBottom != nullptr) {
			checkNear(atBottom->x, worldX, "bottom() x");
			checkNear(atBottom->y, worldY + tile, "bottom() y");
			checkNear(atBottom->width, tile, "bottom() width");
			checkNear(atBottom->height, 0.0f, "bottom() height");
		}

		// -------------------------------------------------------- pooling
		fromGet->kill();
		check(!fromGet->exists, "the killed emitter is dead");
		Emitter* revived = CellEmitter::get(cell);
		check(revived == fromGet, "get() revives the dead regular emitter");
		check(revived->exists, "the revived emitter exists again");

		fromFloor->kill();
		Emitter* revivedFloor = CellEmitter::floor(cell);
		check(revivedFloor == fromFloor, "floor() revives the dead floor emitter");

		// A dead regular emitter must not be taken by the floor pool.
		revived->kill();
		Emitter* otherFloor = CellEmitter::floor(cell);
		check(otherFloor != revived,
		      "floor() does not recycle a regular emitter");
	}

	// ------------------------------------------------------------ no scene
	{
		GameScene::scene = nullptr;
		auto level = spd::makeRef<TestLevel>();
		level->setSize(10, 10);
		Dungeon::level = level;

		check(CellEmitter::get(cell) == nullptr,
		      "get() returns nullptr without a scene");
		check(CellEmitter::floor(cell) == nullptr,
		      "floor() returns nullptr without a scene");
		check(CellEmitter::center(cell) == nullptr,
		      "center() returns nullptr without a scene");
		check(CellEmitter::bottom(cell) == nullptr,
		      "bottom() returns nullptr without a scene");

		Dungeon::level = nullptr;
	}

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("cell_emitter: all %d checks passed\n", g_checks);
	return 0;
}
