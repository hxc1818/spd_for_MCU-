// Headless test for the wave-26A Level wiring:
//   * Door::enter / Door::leave (terrain transition, heroFOV -> Dungeon.observe,
//     the heap and multi-character guards);
//   * Level::createMob() filling mobsToSpawn from MobSpawner.getMobRotation and
//     building entries through the class registry;
//   * Level::occupyCell() on a chasm (Chasm.mobFall), a door (Door.enter, both
//     the flying branch and the non-flying pressCell path), and dry land under
//     a Piranha / PhantomPiranha (dieOnLand).
//
// The Piranha probes override dieOnLand instead of running the real death tail
// (Mob::die's loot/drop path needs a hero and a Heap); the point here is the
// Level wiring and the virtual dispatch, which test_piranhas.cpp already
// covers for the classes themselves. The mob on the chasm is a Rat probe whose
// die() is recorded, for the same reason.
//
// Every map is 7x7 and every actor sits on an interior cell (24 = (3,3)).
//
// No gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>

#include "compat/compat.h"
#include "compat/java_string.h"
#include "compat/java_list.h"
#include "compat/java_math.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/MobSpawner.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/PhantomPiranha.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Piranha.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Rat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/Door.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace levels = spdn::levels;
namespace features = levels::features;
namespace actors = spdn::actors;
namespace mobs = actors::mobs;
namespace items = spdn::items;
namespace watabou = spd::game::com::watabou::utils;

using levels::Level;
using levels::Terrain;

const char* const kPiranhaName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Piranha";
const char* const kPhantomName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.PhantomPiranha";
const char* const kHazardAssistTrackerName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.Trap$"
	"HazardAssistTracker";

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

void checkStr(const char* got, const char* want, const char* what) {
	++g_checks;
	if (std::strcmp(got, want) != 0) {
		std::fprintf(stderr, "FAIL: %s (got \"%s\", want \"%s\")\n", what,
		             got, want);
		++g_failures;
	}
}

// The smallest concrete Level: Level itself is abstract (build/createMobs/
// createItems), exactly like Java.
class TestLevel : public levels::Level {
public:
	const char* javaClassName() const override {
		return "com.shatteredpixel.shatteredpixeldungeon.levels."
		       "TestLevelWiringLevel";
	}

	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
};

// Saves/restores every Dungeon static these cases touch. Actor::clear() makes
// the Door character count and findChar() deterministic per case.
struct WorldScope {
	spd::Ref<levels::Level> oldLevel;
	spd::Ref<actors::hero::Hero> oldHero;
	int32_t oldDepth;

	WorldScope()
	    : oldLevel(spdn::Dungeon::level), oldHero(spdn::Dungeon::hero),
	      oldDepth(spdn::Dungeon::depth) {
		actors::Actor::clear();
		spdn::Dungeon::level = nullptr;
		spdn::Dungeon::hero = nullptr;
		spdn::Dungeon::setHeroCharProvider(nullptr);
		spdn::Dungeon::setObserveHookForTest(nullptr);
		spdn::Dungeon::depth = 0;
		watabou::Random::resetGenerators();
	}

	~WorldScope() {
		actors::Actor::clear();
		spdn::Dungeon::level = oldLevel;
		spdn::Dungeon::hero = oldHero;
		spdn::Dungeon::setHeroCharProvider(nullptr);
		spdn::Dungeon::setObserveHookForTest(nullptr);
		spdn::Dungeon::depth = oldDepth;
		watabou::Random::resetGenerators();
	}
};

int g_observeCalls = 0;
void countObserve() { ++g_observeCalls; }

// A fully open 7x7 floor, installed as Dungeon.level.
spd::Ref<TestLevel> installLevel() {
	const spd::Ref<TestLevel> level = spd::makeRef<TestLevel>();
	level->setSize(7, 7);
	for (int32_t& tile : level->map) {
		tile = Terrain::EMPTY;
	}
	level->buildFlagMaps();
	spdn::Dungeon::level = level;
	return level;
}

// ---------------------------------------------------------------------------
// Door
// ---------------------------------------------------------------------------

void testDoorEnter() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel();
	level->map[24] = Terrain::DOOR;
	level->buildFlagMaps();
	level->heroFOV[24] = 1;
	spdn::Dungeon::setObserveHookForTest(&countObserve);
	g_observeCalls = 0;

	features::Door::enter(24);

	checkEq(level->map[24], Terrain::OPEN_DOOR,
	        "Door::enter sets OPEN_DOOR");
	checkEq(level->passable[24], 1,
	        "Door::enter updates the derived flags (open door is passable)");
	checkEq(g_observeCalls, 1,
	        "Door::enter observes when the cell is in the hero's FOV");

	// Outside the FOV the terrain changes but nothing observes.
	level->map[25] = Terrain::DOOR;
	level->buildFlagMaps();
	level->heroFOV[25] = 0;
	g_observeCalls = 0;

	features::Door::enter(25);

	checkEq(level->map[25], Terrain::OPEN_DOOR,
	        "Door::enter opens the door outside the FOV too");
	checkEq(g_observeCalls, 0, "Door::enter does not observe outside the FOV");
}

void testDoorLeave() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel();
	level->map[24] = Terrain::OPEN_DOOR;
	level->buildFlagMaps();
	level->heroFOV[24] = 1;
	spdn::Dungeon::setObserveHookForTest(&countObserve);

	// No character and no heap: the door shuts.
	g_observeCalls = 0;
	features::Door::leave(24);

	checkEq(level->map[24], Terrain::DOOR, "Door::leave restores DOOR");
	checkEq(g_observeCalls, 1,
	        "Door::leave observes when the cell is in the hero's FOV");

	// Two characters share the cell: the door stays open.
	level->map[24] = Terrain::OPEN_DOOR;
	level->buildFlagMaps();
	const spd::Ref<mobs::Rat> first = spd::makeRef<mobs::Rat>();
	first->pos = 24;
	actors::Actor::add(first);
	const spd::Ref<mobs::Rat> second = spd::makeRef<mobs::Rat>();
	second->pos = 24;
	actors::Actor::add(second);

	g_observeCalls = 0;
	features::Door::leave(24);

	checkEq(level->map[24], Terrain::OPEN_DOOR,
	        "Door::leave keeps the door open while two chars share it");
	checkEq(g_observeCalls, 0, "no observe when the door does not move");

	// One character left: the door shuts behind it.
	actors::Actor::remove(first);
	features::Door::leave(24);
	checkEq(level->map[24], Terrain::DOOR,
	        "Door::leave shuts with one char on the cell");
}

void testDoorLeaveHeap() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel();
	level->map[24] = Terrain::OPEN_DOOR;
	level->buildFlagMaps();
	const spd::Ref<items::Heap> heap = spd::makeRef<items::Heap>();
	heap->pos = 24;
	level->heaps.put(24, heap);

	features::Door::leave(24);

	checkEq(level->map[24], Terrain::OPEN_DOOR,
	        "Door::leave keeps the door open under a heap");
}

// ---------------------------------------------------------------------------
// Level::createMob
// ---------------------------------------------------------------------------

void testCreateMob() {
	WorldScope world;
	spdn::Dungeon::depth = 1;

	// Capture the rotation the first createMob() will build: same seed, same
	// RNG stream, and createMob() calls getMobRotation() before removing.
	watabou::Random::resetGenerators();
	watabou::Random::pushGenerator(0x5EED);
	const spd::ArrayList<const spd::Class*> rotation =
		mobs::MobSpawner::getMobRotation(1);
	check(rotation.size() >= 2, "the depth-1 rotation has at least 2 entries");
	const char* const firstName = rotation.get(0)->name;
	const char* const secondName = rotation.get(1)->name;

	watabou::Random::resetGenerators();
	watabou::Random::pushGenerator(0x5EED);
	const spd::Ref<TestLevel> level = spd::makeRef<TestLevel>();
	const spd::Ref<mobs::Mob> first = level->createMob();
	check(first != nullptr, "createMob() returns a mob");
	checkStr(first->javaClassName(), firstName,
	         "createMob() builds the first rotation entry");
	const spd::Ref<mobs::Mob> second = level->createMob();
	check(second != nullptr, "createMob() returns a second mob");
	checkStr(second->javaClassName(), secondName,
	         "createMob() pops the rotation in order");
	check(first != second, "createMob() builds distinct instances");
}

// ---------------------------------------------------------------------------
// Level::occupyCell
// ---------------------------------------------------------------------------

class ProbePiranha : public mobs::Piranha {
public:
	bool diedOnLand = false;

	void dieOnLand() override { diedOnLand = true; }

	const char* javaClassName() const override { return kPiranhaName; }
};

class ProbePhantom : public mobs::PhantomPiranha {
public:
	bool diedOnLand = false;

	void dieOnLand() override { diedOnLand = true; }

	const char* javaClassName() const override { return kPhantomName; }
};

// A Rat whose die() is recorded instead of running Mob::die's unported
// loot/drop tail.
class ProbeMob : public mobs::Rat {
public:
	bool died = false;

	void die() override {
		died = true;
		HP = 0;
	}
};

void testOccupyPiranhaDryLand() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel();
	const spd::Ref<ProbePiranha> piranha = spd::makeRef<ProbePiranha>();
	piranha->pos = 24;
	piranha->HP = piranha->HT = 20;
	actors::Actor::add(piranha);

	level->occupyCell(*piranha);

	check(piranha->diedOnLand,
	      "occupyCell kills a Piranha on dry land via dieOnLand");
}

void testOccupyPiranhaWater() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel();
	level->map[24] = Terrain::WATER;
	level->buildFlagMaps();
	const spd::Ref<ProbePiranha> piranha = spd::makeRef<ProbePiranha>();
	piranha->pos = 24;
	piranha->HP = piranha->HT = 20;
	actors::Actor::add(piranha);

	level->occupyCell(*piranha);

	check(!piranha->diedOnLand, "water keeps the Piranha alive");
}

void testOccupyPhantomDryLand() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel();
	const spd::Ref<ProbePhantom> phantom = spd::makeRef<ProbePhantom>();
	phantom->pos = 24;
	phantom->HP = phantom->HT = 20;
	actors::Actor::add(phantom);

	level->occupyCell(*phantom);

	check(phantom->diedOnLand,
	      "occupyCell dispatches PhantomPiranha::dieOnLand");
}

void testOccupyChasm() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel();
	level->map[24] = Terrain::CHASM;
	level->buildFlagMaps();
	const spd::Ref<ProbeMob> mob = spd::makeRef<ProbeMob>();
	mob->pos = 24;
	mob->HP = 10;
	actors::Actor::add(mob);

	level->occupyCell(*mob);

	check(mob->died, "occupyCell drops a mob into the chasm via mobFall");
	check(mob->buff(kHazardAssistTrackerName) != nullptr,
	      "Chasm::mobFall prolongs HazardAssistTracker first");
}

void testOccupyDoorFlying() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel();
	level->map[24] = Terrain::DOOR;
	level->buildFlagMaps();
	const spd::Ref<mobs::Rat> rat = spd::makeRef<mobs::Rat>();
	rat->pos = 24;
	rat->flying = true;
	actors::Actor::add(rat);

	level->occupyCell(*rat);

	checkEq(level->map[24], Terrain::OPEN_DOOR,
	        "a flying char opens a door through occupyCell");
}

void testOccupyDoorWalking() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel();
	level->map[24] = Terrain::DOOR;
	level->buildFlagMaps();
	const spd::Ref<mobs::Rat> rat = spd::makeRef<mobs::Rat>();
	rat->pos = 24;
	actors::Actor::add(rat);

	level->occupyCell(*rat);

	checkEq(level->map[24], Terrain::OPEN_DOOR,
	        "a walking char opens a door through pressCell");
}

}  // namespace

int main() {
	testDoorEnter();
	testDoorLeave();
	testDoorLeaveHeap();
	testCreateMob();
	testOccupyPiranhaDryLand();
	testOccupyPiranhaWater();
	testOccupyPhantomDryLand();
	testOccupyChasm();
	testOccupyDoorFlying();
	testOccupyDoorWalking();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d/%d checks failed\n", g_failures, g_checks);
		return 1;
	}
	std::printf("all %d checks passed\n", g_checks);
	return 0;
}
