// Unit tests for com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Blob.
//
// WHAT THIS PINS, and why each section would fail if someone "improved" the
// port:
//
//  1. Defaults: volume 0, EMPTY cur/off (Java null), empty area,
//     alwaysVisible false, no emitter, no pending flag cells, actPriority
//     BLOB_PRIO (the instance initializer), the dotted class name,
//     isInstanceOf, landmark() == nullptr and tileDesc() empty (Java null).
//  2. seed(): cur/off allocation, per-cell amounts, volume accumulation and
//     the area union -- plus setupArea() rebuilding the bounding box from cur
//     alone (the act() path when area was cleared).
//  3. evolve(): the diffusion formula, the DECAY BY ONE, the volume sum, and
//     the area growing while the loop is running (Java re-reads the bounds
//     every iteration). Values are computed by hand from Blob.java:156-207
//     on a 5x5 open level with 10 at cell 12.
//  4. act(): spends TICK, resets volume, evolves, swaps cur/off, and the
//     volume==0 branch clears the area and copies cur into off.
//  5. clear()/fullyClear(): volume accounting, zeroed cell, and the
//     reallocation to Dungeon.level.length().
//  6. Bundle round-trip: the exact save keys "cur"/"start"/"length", the
//     trimmed payload, the restore into a fresh object (volume recomputed),
//     and the "volume == 0 writes no cur key" rule.
//  7. The static seed family: reuse of the instance already in level.blobs,
//     insertion, the 3-arg overload reading Dungeon.level, volumeAt(), and
//     the Java-null path when the registry has no such class.
//  8. The class registry: findClass(name) resolves, the factory constructs a
//     Blob, and its javaClassName()/isInstanceOf() agree with the entry.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"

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

const char* const kBlobName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Blob";

}  // namespace

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace blobs {

// The smallest concrete Blob that exposes the protected surface the Java
// tests would reach with reflection: off, cellsToFlagUpdate, evolve and
// setupArea.
class TestBlob : public Blob {
public:
	using Blob::cellsToFlagUpdate;
	using Blob::evolve;
	using Blob::off;
	using Blob::setupArea;
};

}  // namespace blobs
}  // namespace actors

namespace levels {

// The smallest concrete Level: a configurable open grid.
class BlobTestLevel : public Level {
public:
	const char* javaClassName() const override {
		return "com.spdtest.blobs.BlobTestLevel";
	}

	void configure(int w, int h) { setSize(w, h); }

protected:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
};

}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd

namespace {

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Dungeon;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::Actor;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::blobs::Blob;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::blobs::
	TestBlob;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::
	BlobTestLevel;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::Level;

// 5x5 open level, installed as Dungeon.level for the sections that need it.
spd::Ref<BlobTestLevel> makeLevel() {
	spd::Ref<BlobTestLevel> level = spd::makeRef<BlobTestLevel>();
	level->configure(5, 5);
	Dungeon::level = level;
	return level;
}

void testDefaults() {
	TestBlob b;
	check(b.volume == 0, "default volume is 0");
	check(b.cur.empty(), "default cur is Java null (empty)");
	check(b.off.empty(), "default off is Java null (empty)");
	check(b.area.isEmpty(), "default area is empty");
	check(b.area.left == 0 && b.area.top == 0 && b.area.right == 0 &&
	          b.area.bottom == 0,
	      "default area is Rect()");
	check(!b.alwaysVisible, "default alwaysVisible is false");
	check(b.emitter == nullptr, "default emitter is null");
	check(b.cellsToFlagUpdate.isEmpty(), "default cellsToFlagUpdate is empty");
	check(b.actPriority() == Actor::BLOB_PRIO, "actPriority is BLOB_PRIO");
	check(std::strcmp(b.javaClassName(), kBlobName) == 0,
	      "javaClassName is the dotted Blob name");
	check(b.isInstanceOf(kBlobName), "isInstanceOf(Blob)");
	check(!b.isInstanceOf(
	          "com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Buff"),
	      "isInstanceOf(Buff) is false");
	check(b.landmark() == nullptr, "landmark is Java null");
	check(b.tileDesc().isEmpty(), "tileDesc is Java null (empty String)");
}

void testSeedAndSetupArea() {
	const spd::Ref<BlobTestLevel> level = makeLevel();

	TestBlob b;
	b.seed(*level, 12, 5);
	check(b.volume == 5, "seed volume");
	check(b.cur.size() == 25u, "seed allocates cur to level length");
	check(b.off.size() == 25u, "seed allocates off to cur length");
	check(b.cur[12] == 5, "seed writes the cell");
	check(b.area.left == 2 && b.area.top == 2 && b.area.right == 3 &&
	          b.area.bottom == 3,
	      "seed unions one cell into the area");

	b.seed(*level, 6, 3);
	check(b.volume == 8, "second seed accumulates volume");
	check(b.cur[6] == 3, "second seed writes its cell");
	check(b.area.left == 1 && b.area.top == 1 && b.area.right == 3 &&
	          b.area.bottom == 3,
	      "second seed grows the area");

	// setupArea() rebuilds the box from cur alone, like act() does when the
	// area was cleared but cur still has amounts.
	b.area.setEmpty();
	check(b.area.isEmpty(), "area cleared");
	b.setupArea();
	check(b.area.left == 1 && b.area.top == 1 && b.area.right == 3 &&
	          b.area.bottom == 3,
	      "setupArea rebuilds the box from cur");
}

void testEvolve() {
	const spd::Ref<BlobTestLevel> level = makeLevel();

	TestBlob b;
	b.seed(*level, 12, 10);
	b.evolve();

	// Blob.java:156-207 on a 5x5 open map, hand-computed: the centre decays
	// 10 -> 1 after averaging with 4 empty neighbours ((10+0*4)/5 - 1), and
	// the ring around it picks up the spread values.
	check(b.volume == 16, "evolve volume (10 + 6 spread)");
	check(b.off[12] == 1, "evolve centre value");
	check(b.off[7] == 2, "evolve north neighbour value");
	check(b.off[11] == 1, "evolve west neighbour value");
	check(b.off[13] == 1, "evolve east neighbour value");
	check(b.off[17] == 1, "evolve south neighbour value");
	check(b.area.left == 1 && b.area.top == 1 && b.area.right == 4 &&
	          b.area.bottom == 4,
	      "evolve grows the area while iterating");
	check(b.cur[12] == 10, "evolve leaves cur untouched");
}

void testAct() {
	const spd::Ref<BlobTestLevel> level = makeLevel();
	Actor::clear();

	TestBlob b;
	b.seed(*level, 12, 10);
	check(b.act(), "act returns true");
	check(b.cooldown() == 1.0f, "act spends TICK");
	check(b.volume == 6, "act resets volume then evolves");
	check(b.cur[12] == 1, "act swaps the evolved field into cur");
	check(b.off[12] == 10, "act moves the old cur into off");
	check(b.cellsToFlagUpdate.isEmpty(), "act clears cellsToFlagUpdate");

	// The volume == 0 branch: clear the area and copy cur into off.
	b.volume = 0;
	check(b.act(), "act returns true with no volume");
	check(b.cooldown() == 2.0f, "act always spends TICK");
	check(b.area.isEmpty(), "act clears the area when volume is 0");
	check(b.off == b.cur, "act copies cur into off when volume is 0");
}

void testClearAndFullyClear() {
	const spd::Ref<BlobTestLevel> level = makeLevel();

	TestBlob b;
	b.seed(*level, 12, 5);
	b.seed(*level, 7, 3);
	b.clear(12);
	check(b.volume == 3, "clear subtracts the cell from volume");
	check(b.cur[12] == 0, "clear zeroes the cell");
	b.clear(12);
	check(b.volume == 3, "clearing an empty cell changes nothing");

	b.fullyClear();
	check(b.volume == 0, "fullyClear resets volume");
	check(b.area.isEmpty(), "fullyClear resets the area");
	check(b.cur.size() == 25u, "fullyClear reallocates cur");
	check(b.off.size() == 25u, "fullyClear reallocates off");
	bool allZero = true;
	for (int32_t v : b.cur) {
		if (v != 0) allZero = false;
	}
	check(allZero, "fullyClear zeroes cur");
	allZero = true;
	for (int32_t v : b.off) {
		if (v != 0) allZero = false;
	}
	check(allZero, "fullyClear zeroes off");
}

void testBundle() {
	const spd::Ref<BlobTestLevel> level = makeLevel();

	TestBlob b;
	b.seed(*level, 12, 7);
	b.seed(*level, 8, 2);

	spd::Bundle bundle;
	b.storeInBundle(bundle);
	check(bundle.contains("cur"), "bundle has cur");
	check(bundle.contains("start"), "bundle has start");
	check(bundle.contains("length"), "bundle has length");
	check(bundle.contains("time"), "bundle has Actor time");
	check(bundle.contains("id"), "bundle has Actor id");
	check(bundle.getInt("start") == 8, "start is the first nonzero cell");
	check(bundle.getInt("length") == 25, "length is cur.length");
	const std::vector<int> data = bundle.getIntArray("cur");
	check(data.size() == 5u, "cur is trimmed to [start, end]");
	check(data.size() == 5u && data[0] == 2 && data[1] == 0 && data[2] == 0 &&
	          data[3] == 0 && data[4] == 7,
	      "trimmed payload keeps the offsets");

	TestBlob restored;
	restored.restoreFromBundle(bundle);
	check(restored.volume == 9, "restore recomputes volume from the payload");
	check(restored.cur.size() == 25u, "restore allocates cur to length");
	check(restored.off.size() == 25u, "restore allocates off");
	check(restored.cur[8] == 2, "restore places the first value");
	check(restored.cur[12] == 7, "restore places the last value");

	// volume == 0 writes no cur (Blob.java:60).
	spd::Bundle emptyBundle;
	TestBlob empty;
	empty.storeInBundle(emptyBundle);
	check(!emptyBundle.contains("cur"), "empty blob writes no cur key");
	check(emptyBundle.contains("time"), "empty blob still stores Actor time");
}

void testStaticSeed() {
	const spd::Ref<BlobTestLevel> level = makeLevel();
	Actor::clear();
	level->blobs.clear();

	const spd::Class* const type = spd::findClass(kBlobName);
	check(type != nullptr, "Blob is in the class registry");
	if (type == nullptr) return;

	const spd::Ref<Blob> first = Blob::seed(12, 5, type, *level);
	check(first != nullptr, "static seed constructs a Blob");
	check(level->blobs.get(type) == first, "static seed stores the instance");
	check(first->volume == 5, "static seed seeds the instance");
	check(Blob::volumeAt(12, type) == 5, "volumeAt reads the seeded cell");

	const spd::Ref<Blob> second = Blob::seed(12, 3, type, *level);
	check(second == first, "static seed reuses the existing instance");
	check(first->volume == 8, "static seed accumulates on reuse");

	// The 3-arg overload reads Dungeon.level (set by makeLevel()).
	const spd::Ref<Blob> third = Blob::seed(6, 2, type);
	check(third == first, "3-arg seed uses Dungeon.level");
	check(first->volume == 10, "3-arg seed accumulates");
	check(Blob::volumeAt(6, type) == 2, "volumeAt sees the 3-arg seed");

	// Java-null path: an unknown registry name constructs nothing and the
	// map is not touched (Reflection.newInstance returns null in Java).
	const spd::Class unknown = {"com.spdtest.blobs.NotRegistered", nullptr};
	const spd::Ref<Blob> none = Blob::seed(12, 5, &unknown, *level);
	check(none == nullptr, "unknown class seeds nothing");
	check(Blob::volumeAt(12, &unknown) == 0, "unknown class volumeAt is 0");

	level->blobs.clear();
}

void testRegistry() {
	const spd::Class* const type = spd::findClass(kBlobName);
	check(type != nullptr, "findClass resolves the dotted name");
	if (type == nullptr) return;
	check(std::strcmp(type->name, kBlobName) == 0, "registry name is exact");
	check(type->factory != nullptr, "registry entry has a factory");

	spd::Bundlable* const raw = type->factory();
	check(raw != nullptr, "factory constructs");
	if (raw == nullptr) return;
	Blob* const made = static_cast<Blob*>(raw);
	check(std::strcmp(made->javaClassName(), kBlobName) == 0,
	      "constructed object reports the registry name");
	check(made->isInstanceOf(kBlobName), "constructed object isInstanceOf");
	delete made;

	spd::Bundlable* const viaHelper = spd::newInstance(kBlobName);
	check(viaHelper != nullptr, "newInstance constructs through the registry");
	delete viaHelper;
}

}  // namespace

int main() {
	testDefaults();
	testSeedAndSetupArea();
	testEvolve();
	testAct();
	testClearAndFullyClear();
	testBundle();
	testStaticSeed();
	testRegistry();

	Dungeon::level = nullptr;
	Actor::clear();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d/%d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("OK %d checks\n", g_checks);
	return 0;
}
