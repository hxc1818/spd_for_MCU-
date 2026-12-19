// SPD-MCU -- Level's Blob seams (SPN v4.0.3).
//
// WHAT THIS PINS
//  Level.cpp's six Blob seams, against the real Blob/Web ports:
//  1. Level::restoreFromBundle()/storeInBundle() round-trip level.blobs:
//     the Web and Fire entries keep their registry Class keys, their
//     Blob save payload (cur/volume), and a restored level re-stores the
//     "blobs" member identically.
//  2. Level::buildFlagMaps() calls Blob::onBuildFlagMaps(): a seeded Web
//     re-marks its cells solid + flamable after the terrain flags are rebuilt.
//  3. Level::updateCellFlags(cell) calls Blob::onUpdateCellFlags(): the same
//     re-mark for a single cell, and only for cells the web occupies.
//  4. Level::destroy(pos) clears the Web blob at pos (Blob::clear through
//     Web::clear) and still burns a flammable/empty tile to EMBERS.
//  5. Level::pressCell(cell) hard-press clears the Web blob at the cell.
//  6. Level::occupyCell(ch):
//       - a non-immune char standing on a web clears it and is rooted by the
//         real Web::affectChar()/Roots buff;
//       - a Web-immune char (Spinner) leaves the web and is not rooted;
//       - the SacrificialFire Marked branch is ported (Wave 56; pinned in
//         tests/levels/test_wave56_level_tails.cpp, not here).
//
// FATAL PATHS (documented, never run in-process -- throwJavaException aborts):
//   * occupyCell on water with a Burning/Ooze char, or on grass/embers for the
//     hero: unportedMethod refusals (Burning/Ooze::act; hero talents and
//     Regeneration).
//   * Web::use(): BlobEmitter/WebParticle are unported.
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/json.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Fire.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Web.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Rat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Spinner.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace levels = game::levels;
namespace actors = game::actors;
namespace blobs = actors::blobs;
namespace mobs = actors::mobs;

const char* const kWebName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Web";
const char* const kFireName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Fire";
const char* const kRootsName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Roots";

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

// The smallest concrete Level, exactly like Level is abstract in Java.
class TestLevel : public levels::Level {
public:
	const char* javaClassName() const override {
		return "com.testlevels.LevelBlobsTestLevel";
	}

protected:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
};

// Fresh global state for one case; the destructor puts it back.
struct WorldScope {
	spd::Ref<levels::Level> oldLevel;
	spd::Ref<actors::hero::Hero> oldHero;

	WorldScope()
	    : oldLevel(game::Dungeon::level), oldHero(game::Dungeon::hero) {
		actors::Actor::clear();
		game::Dungeon::level = nullptr;
		game::Dungeon::hero = nullptr;
		game::Dungeon::depth = 0;
	}

	~WorldScope() {
		actors::Actor::clear();
		game::Dungeon::level = oldLevel;
		game::Dungeon::hero = oldHero;
	}
};

// An all-floor w x h level installed as Dungeon.level. The border is forced
// solid by buildFlagMaps(), so tests use interior cells only.
spd::Ref<TestLevel> installLevel(int w = 9, int h = 9) {
	const spd::Ref<TestLevel> level = spd::makeRef<TestLevel>();
	level->setSize(w, h);
	for (int32_t& tile : level->map) tile = levels::Terrain::EMPTY;
	level->buildFlagMaps();
	level->cleanWalls();
	game::Dungeon::level = level;
	return level;
}

const spd::Class* webType() {
	const spd::Class* const type = spd::findClass(kWebName);
	check(type != nullptr, "Web is registered");
	return type;
}

spd::Ref<blobs::Blob> seedWeb(levels::Level& level, int cell, int amount) {
	const spd::Class* const type = webType();
	if (type == nullptr) return nullptr;
	return blobs::Blob::seed(cell, amount, type, level);
}

// ---------------------------------------------------------------------------
// 1. Web::seed -> Level::updateCellFlags -> Blob::onUpdateCellFlags
// ---------------------------------------------------------------------------
void testSeedUpdatesFlags() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel();

	const spd::Ref<blobs::Blob> web = seedWeb(*level, 12, 3);  // (3,1)
	check(web != nullptr, "Blob::seed installs a Web");
	if (web == nullptr) return;

	check(level->blobs.get(webType()) == web,
	      "the level's blob map is keyed by Web's registry Class");
	checkEq(web->volume, 3, "seeded volume");
	checkEq(web->cur[12], 3, "seeded cell amount");
	check(level->solid[12] != 0, "seed's updateCellFlags marks the web solid");
	check(level->flamable[12] != 0,
	      "seed's updateCellFlags marks the web flamable");
	checkEq(level->solid[13], 0, "a web-free interior cell stays non-solid");
}

// ---------------------------------------------------------------------------
// 2. Level::updateCellFlags(cell) dispatches per blob
// ---------------------------------------------------------------------------
void testUpdateCellFlagsDispatch() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel();
	seedWeb(*level, 12, 2);

	// Wipe what the seed wrote, then let the level re-derive it.
	level->solid[12] = 0;
	level->flamable[12] = 0;
	level->updateCellFlags(12);
	check(level->solid[12] != 0, "updateCellFlags re-marks the web cell solid");
	check(level->flamable[12] != 0,
	      "updateCellFlags re-marks the web cell flamable");

	level->solid[13] = 0;
	level->flamable[13] = 0;
	level->updateCellFlags(13);
	checkEq(level->solid[13], 0, "updateCellFlags leaves a web-free cell alone");
	checkEq(level->flamable[13], 0,
	        "updateCellFlags leaves a web-free flamable flag alone");
}

// ---------------------------------------------------------------------------
// 3. Level::buildFlagMaps() dispatches per blob
// ---------------------------------------------------------------------------
void testBuildFlagMapsDispatch() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel();
	seedWeb(*level, 12, 2);

	level->solid[12] = 0;
	level->flamable[12] = 0;
	level->buildFlagMaps();
	check(level->solid[12] != 0, "buildFlagMaps re-applies the web's solid");
	check(level->flamable[12] != 0,
	      "buildFlagMaps re-applies the web's flamable");
	checkEq(level->solid[13], 0, "buildFlagMaps keeps other cells at terrain");
}

// ---------------------------------------------------------------------------
// 4. Level::destroy(pos) clears the Web blob
// ---------------------------------------------------------------------------
void testDestroyClearsWeb() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel();
	const spd::Ref<blobs::Blob> web = seedWeb(*level, 12, 5);
	check(web != nullptr, "destroy case has a web");
	if (web == nullptr) return;

	level->destroy(12);
	checkEq(level->map[12], levels::Terrain::EMBERS,
	        "destroy burns an empty tile to EMBERS");
	checkEq(web->cur[12], 0, "destroy clears the web at the cell");
	checkEq(web->volume, 0, "destroy consumes the web's volume");

	// A cell without web still destroys fine while a blob is installed
	// (the old stub refused whenever any blob existed).
	seedWeb(*level, 20, 2);
	level->destroy(13);
	checkEq(level->map[13], levels::Terrain::EMBERS,
	        "destroy works on a web-free cell while a blob is installed");
	checkEq(web->cur[20], 2, "destroy does not touch another web cell");
}

// ---------------------------------------------------------------------------
// 5. Level::pressCell(cell) hard press clears the Web
// ---------------------------------------------------------------------------
void testPressCellClearsWeb() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel();
	const spd::Ref<blobs::Blob> web = seedWeb(*level, 12, 3);
	check(web != nullptr, "pressCell case has a web");
	if (web == nullptr) return;

	level->pressCell(12);
	checkEq(web->cur[12], 0, "a hard press clears the web at the cell");
	checkEq(web->volume, 0, "a hard press consumes the web's volume");
}

// ---------------------------------------------------------------------------
// 6. Level::occupyCell(ch)
// ---------------------------------------------------------------------------
void testOccupyCellRoots() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel();
	const spd::Ref<blobs::Blob> web = seedWeb(*level, 12, 5);
	check(web != nullptr, "occupyCell case has a web");
	if (web == nullptr) return;

	const spd::Ref<mobs::Rat> rat = spd::makeRef<mobs::Rat>();
	rat->pos = 12;
	level->occupyCell(*rat);

	checkEq(web->cur[12], 0, "occupyCell clears the web under the char");
	checkEq(web->volume, 0, "occupyCell consumes all the web volume");
	check(rat->rooted, "Web::affectChar roots the char");
	check(rat->buff(kRootsName) != nullptr,
	      "Web::affectChar attaches the real Roots buff");
}

void testOccupyCellImmune() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel();
	const spd::Ref<blobs::Blob> web = seedWeb(*level, 12, 4);
	check(web != nullptr, "immune case has a web");
	if (web == nullptr) return;

	const spd::Ref<mobs::Spinner> spinner = spd::makeRef<mobs::Spinner>();
	spinner->pos = 12;
	level->occupyCell(*spinner);

	checkEq(web->cur[12], 4, "a Web-immune char leaves the web in place");
	checkEq(web->volume, 4, "a Web-immune char consumes no volume");
	check(!spinner->rooted, "a Web-immune char is not rooted");
	check(spinner->buff(kRootsName) == nullptr,
	      "a Web-immune char gets no Roots buff");
}

// ---------------------------------------------------------------------------
// 7. Level save/restore of the blob map
// ---------------------------------------------------------------------------
void testBlobSaveRestore() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel(7, 7);

	// Keep Fire.cpp (and its registration) in the link: Fire is seeded only
	// through the registry name below.
	const spd::Ref<blobs::Fire> fireAnchor = spd::makeRef<blobs::Fire>();
	(void)fireAnchor;
	const spd::Class* const fireType = spd::findClass(kFireName);
	check(fireType != nullptr, "Fire is registered");

	const spd::Ref<blobs::Blob> web = seedWeb(*level, 12, 3);
	check(web != nullptr, "save case has a web");
	if (web == nullptr || fireType == nullptr) return;
	const spd::Ref<blobs::Blob> fire = blobs::Blob::seed(20, 2, fireType, *level);
	check(fire != nullptr, "save case has a fire");
	if (fire == nullptr) return;

	spd::Bundle saved;
	level->storeInBundle(saved);

	const spd::json::Value* const blobArray = saved.jsonValue()->get("blobs");
	check(blobArray != nullptr && blobArray->isArray(),
	      "the blobs member is an array");
	if (blobArray == nullptr) return;
	checkEq(static_cast<long long>(blobArray->length()), 2,
	        "both blobs are written");
	bool sawWeb = false;
	bool sawFire = false;
	for (size_t i = 0; i < blobArray->length(); i++) {
		const spd::json::Value* const entry = blobArray->at(i);
		const spd::json::Value* const name =
			entry == nullptr ? nullptr : entry->get("__className");
		if (name != nullptr && name->isString()) {
			sawWeb = sawWeb || name->asString() == kWebName;
			sawFire = sawFire || name->asString() == kFireName;
		}
	}
	check(sawWeb, "the Web's Java class name is written");
	check(sawFire, "the Fire's Java class name is written");

	const spd::Ref<TestLevel> restored = spd::makeRef<TestLevel>();
	game::Dungeon::level = restored;
	restored->restoreFromBundle(saved);

	checkEq(restored->width(), 7, "restored width");
	checkEq(restored->height(), 7, "restored height");
	const spd::Ref<blobs::Blob> restoredWeb = restored->blobs.get(webType());
	const spd::Ref<blobs::Blob> restoredFire =
		restored->blobs.get(fireType);
	check(restoredWeb != nullptr, "the Web is restored under its Class key");
	check(restoredFire != nullptr, "the Fire is restored under its Class key");
	if (restoredWeb != nullptr) {
		checkEq(restoredWeb->volume, 3, "the Web's volume round-trips");
		checkEq(restoredWeb->cur[12], 3, "the Web's cur round-trips");
	}
	if (restoredFire != nullptr) {
		checkEq(restoredFire->volume, 2, "the Fire's volume round-trips");
		checkEq(restoredFire->cur[20], 2, "the Fire's cur round-trips");
	}
	check(restored->solid[12] != 0,
	      "restore's buildFlagMaps re-applies the Web's solid");
	check(restored->flamable[12] != 0,
	      "restore's buildFlagMaps re-applies the Web's flamable");

	spd::Bundle resaved;
	restored->storeInBundle(resaved);
	const spd::json::Value* const resavedArray =
		resaved.jsonValue()->get("blobs");
	check(resavedArray != nullptr &&
	          resavedArray->dump() == blobArray->dump(),
	      "the blobs member re-stores byte-identically");
}

}  // namespace

int main() {
	testSeedUpdatesFlags();
	testUpdateCellFlagsDispatch();
	testBuildFlagMapsDispatch();
	testDestroyClearsWeb();
	testPressCellClearsWeb();
	testOccupyCellRoots();
	testOccupyCellImmune();
	testBlobSaveRestore();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d/%d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("test_level_blobs: all %d checks passed\n", g_checks);
	return 0;
}
