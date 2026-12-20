// Wave 65 lane A: targetedCell call sites + Level targeted_cells round-trip.
//
// WHAT THIS PINS
//  1. Level::storeInBundle writes TargetedCell.cells.valueList() under
//     "targeted_cells" (even when empty), Level::restoreFromBundle clears the
//     table, re-indexes the saved reticles by cell and keeps them alive as
//     Level-owned Refs, and an expired reticle leaves the table.
//  2. GameScene::create() adopts those Level-owned Refs into its targetedCells
//     group (Java :353-356): after the scene boots the Level list is empty,
//     the group owns the same object the table indexes, and expiring it
//     removes it from both.
//
// The 12 mob call sites (YogDzewa, RipperDemon, Elemental, DM300, CrystalSpire,
// VaultBossElemental, VaultSentry, VaultLaser, GnollSapper, GnollGeomancer,
// SuperNovaTracker, ChaoticCenser) all funnel into GameScene::targetedCell,
// so the scene case creates its reticle through that hook -- the same effect
// every mob site produces.
//
// No gtest: plain checks and a nonzero exit, following
// tests/ui/test_wave64_combat_effects.cpp.

#include <cstddef>
#include <cstdint>
#include <cstdio>

#include "hal/hal.h"
#include "hal_stub.h"

#include "compat/Bundle.h"
#include "compat/compat.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/TargetedCell.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Notes.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Texture.h"

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace noosa = spd::game::com::watabou::noosa;
namespace hero = spdn::actors::hero;
namespace effects = spdn::effects;
namespace scenes = spdn::scenes;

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

void checkEq(long long got, long long want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %lld, want %lld)\n", what, got,
		             want);
		++g_failures;
	}
}

void step(const char* what) {
	std::printf("[wave65a] %s\n", what);
	std::fflush(stdout);
}

int finish() {
	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave65 targeted cells: all %d checks passed\n", g_checks);
	return 0;
}

// Dungeon.hero as a Char (the provider Dungeon::newGame installs in a run).
spdn::actors::Char* heroAsChar() {
	return spdn::Dungeon::hero.get();
}

spd::Ref<noosa::Texture> makeTexture(int w, int h) {
	return spd::makeRef<noosa::Texture>(
	    spd::makeRef<noosa::Bitmap>(w, h, 0xFFFFFFFFu));
}

// The smallest concrete Level (Level is abstract), like test_wave64.
class TestLevel : public spdn::levels::Level {
public:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
	const char* javaClassName() const override {
		return "com.shatteredpixel.shatteredpixeldungeon.levels."
		       "TestWave65TargetedCellLevel";
	}
};

// A fully open 9x9 floor.
spd::Ref<TestLevel> openLevel() {
	const spd::Ref<TestLevel> level = spd::makeRef<TestLevel>();
	level->setSize(9, 9);
	for (int32_t& tile : level->map) {
		tile = spdn::levels::Terrain::EMPTY;
	}
	level->buildFlagMaps();
	level->cleanWalls();
	return level;
}

// ---------------------------------------------------------------------------
// 1. The Level save round-trip, no scene.
// ---------------------------------------------------------------------------

void testLevelRoundTrip() {
	step("Level: targeted_cells store/restore/expire");
	effects::TargetedCell::setTexture(makeTexture(16, 16));
	effects::TargetedCell::cells.clear();

	const spd::Ref<TestLevel> level = openLevel();
	spdn::Dungeon::level = level;

	// The reticle a mob's GameScene::targetedCell(pos, delay) creates. With
	// no scene there is no group to own it, so the static table is populated
	// directly -- reset() would need the scene's tilemap and icon sheet. The
	// local Ref owns it until after the save; the table only indexes it.
	const spd::Ref<effects::TargetedCell> original =
		spd::makeRef<effects::TargetedCell>();
	original->pos = 30;
	original->time = 5.0f;
	effects::TargetedCell::cells.put(original->pos, original.get());

	spd::Bundle bundle;
	level->storeInBundle(bundle);
	check(bundle.contains("targeted_cells"),
	      "the save carries targeted_cells");

	// Save/load boundary: drop the index entry while the original still
	// exists, then let the save's objects be rebuilt by restore.
	effects::TargetedCell::cells.clear();

	const spd::Ref<TestLevel> restored = spd::makeRef<TestLevel>();
	restored->restoreFromBundle(bundle);
	spdn::Dungeon::level = restored;

	checkEq(static_cast<long long>(restored->targetedCells.size()), 1,
	        "one reticle restored");
	if (restored->targetedCells.size() == 1) {
		effects::TargetedCell* const cell =
			restored->targetedCells[0].get();
		check(cell != nullptr, "the restored reticle exists");
		if (cell != nullptr) {
			checkEq(cell->pos, 30, "the cell position survives");
			// Java stores a float and reads it back as an int
			// (TargetedCell.restoreFromBundle), so 5.0f survives exactly.
			check(cell->time == 5.0f, "the cell time survives");
			check(effects::TargetedCell::cells.get(30) == cell,
			      "the cells table indexes the restored reticle");
		}

		// Expire it: fixTime pulls the deadline into the past, one faded
		// frame removes it from the table and kills it.
		effects::TargetedCell::fixTime(100.0f);
		noosa::Game::elapsed = 1.0f;
		restored->targetedCells[0]->update();
		noosa::Game::elapsed = 0.0f;
		check(!effects::TargetedCell::cells.containsKey(30),
		      "the expired reticle leaves the cells table");
		check(!restored->targetedCells[0]->alive,
		      "the expired reticle is dead");
	}

	// Java clears the table at the start of restore (:469), with or without
	// the targeted_cells key.
	{
		const spd::Ref<effects::TargetedCell> stray =
			spd::makeRef<effects::TargetedCell>();
		stray->pos = 7;
		effects::TargetedCell::cells.put(7, stray.get());
		spd::Bundle noKey;
		restored->storeInBundle(noKey);
		noKey.remove("targeted_cells");
		const spd::Ref<TestLevel> cleared = spd::makeRef<TestLevel>();
		cleared->restoreFromBundle(noKey);
		check(!effects::TargetedCell::cells.containsKey(7),
		      "restore clears the table even without the key");
	}

	// Java writes the collection unconditionally (:506), empty or not.
	effects::TargetedCell::cells.clear();
	spd::Bundle empty;
	restored->storeInBundle(empty);
	check(empty.contains("targeted_cells"),
	      "an empty table still writes targeted_cells");

	effects::TargetedCell::cells.clear();
	spdn::Dungeon::level = nullptr;
}

// ---------------------------------------------------------------------------
// 2. The GameScene restore loop.
// ---------------------------------------------------------------------------

void testSceneAdoptsRestoredCells() {
	step("GameScene: adopts the restored reticle, then it expires");
	effects::TargetedCell::setTexture(makeTexture(16, 16));
	effects::TargetedCell::cells.clear();

	const spd::Ref<TestLevel> level = openLevel();
	spdn::Dungeon::level = level;
	spdn::Dungeon::hero = spd::makeRef<hero::Hero>();
	spdn::Dungeon::hero->pos = 45;
	spdn::Dungeon::hero->heroClass = hero::HeroClass::WARRIOR;
	spdn::Dungeon::setHeroCharProvider(&heroAsChar);
	spdn::Dungeon::depth = 1;
	spdn::journal::Notes::reset();
	spdn::Dungeon::observe();
	hero::talent::initClassTalents(*spdn::Dungeon::hero);

	spd::Bundle bundle;
	int savedPos = -1;
	float savedTime = 0.0f;
	{
		noosa::Game game(&scenes::GameScene::createScene, 480, 320);
		game.create();
		game.setFrameDelta(1.0f / 60.0f);
		for (int frame = 0; frame < 40; ++frame) {
			game.render();
		}
		check(scenes::GameScene::scene != nullptr,
		      "the first GameScene is active");

		// Every mob site funnels here.
		effects::TargetedCell* const cell =
			scenes::GameScene::targetedCell(45, 2.0f);
		check(cell != nullptr, "the mob hook creates a reticle");
		if (cell != nullptr) {
			savedPos = cell->pos;
			savedTime = cell->time;
			level->storeInBundle(bundle);
		}
		game.destroy();
	}

	check(savedPos >= 0, "a reticle was saved");

	// The scene's table entries are gone with it; load the save.
	effects::TargetedCell::cells.clear();
	const spd::Ref<TestLevel> restored = openLevel();
	restored->restoreFromBundle(bundle);
	spdn::Dungeon::level = restored;
	spdn::Dungeon::hero->pos = 45;
	spdn::Dungeon::observe();

	checkEq(static_cast<long long>(restored->targetedCells.size()), 1,
	        "the save restored one Level-owned reticle");
	effects::TargetedCell* const restoredCell =
		restored->targetedCells.empty()
		    ? nullptr
		    : restored->targetedCells[0].get();

	{
		noosa::Game game(&scenes::GameScene::createScene, 480, 320);
		game.create();
		game.setFrameDelta(1.0f / 60.0f);
		// The scene is created on the first frame; a few frames are enough and
		// keep Actor time well before the restored reticle's deadline.
		for (int frame = 0; frame < 10; ++frame) {
			game.render();
		}
		check(scenes::GameScene::scene != nullptr,
		      "the second GameScene is active");

		if (scenes::GameScene::scene != nullptr && restoredCell != nullptr) {
			check(restored->targetedCells.empty(),
			      "the scene adopts the Level-owned Refs");
			check(scenes::GameScene::scene->targetedCells != nullptr &&
			          scenes::GameScene::scene->targetedCells->indexOf(
			              restoredCell) >= 0,
			      "the targetedCells group owns the restored reticle");
			check(effects::TargetedCell::cells.get(savedPos) == restoredCell,
			      "the cells table still indexes the restored reticle");
			// Java stores a float and reads it back as an int.
			check(restoredCell->time ==
			          static_cast<float>(static_cast<int>(savedTime)),
			      "the saved time survives Java's int-truncating read");

			effects::TargetedCell::fixTime(100.0f);
			noosa::Game::elapsed = 1.0f;
			restoredCell->update();
			noosa::Game::elapsed = 0.0f;
			check(!effects::TargetedCell::cells.containsKey(savedPos),
			      "the expired reticle leaves the cells table");
			check(scenes::GameScene::scene->targetedCells->countLiving() ==
			          0,
			      "the expired reticle leaves the targetedCells group");
		}
		game.destroy();
	}

	effects::TargetedCell::cells.clear();
	spdn::Dungeon::hero = nullptr;
	spdn::Dungeon::setHeroCharProvider(nullptr);
	spdn::Dungeon::level = nullptr;
}

}  // namespace

int main() {
	hal_stub_reset_display();
	hal_stub_reset_input();
	if (hal_display_init(480, 320) != HAL_OK) {
		std::fprintf(stderr, "display init failed\n");
		return 1;
	}

	// Placeholder sheets of the real dimensions, like test_wave64.
	spdn::sprites::ItemSpriteSheet::init(
	    spd::makeRef<noosa::Texture>(spd::makeRef<noosa::Bitmap>(256, 512, 0u)),
	    spd::makeRef<noosa::Texture>(spd::makeRef<noosa::Bitmap>(128, 64, 0u)));

	testLevelRoundTrip();
	testSceneAdoptsRestoredCells();

	return finish();
}
