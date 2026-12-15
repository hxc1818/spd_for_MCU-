// Headless test for the wave-23 blobs:
//   actors/blobs/Blizzard, Inferno, GooWarn.
//
// WHAT THIS PINS, and why each section would fail if someone "improved" the
// port:
//  1. Identity: javaClassName()/isInstanceOf() agree with the registry names,
//     the act priorities are Java's (GooWarn keeps MOB_PRIO + 1, the other two
//     stay BLOB_PRIO), and tileDesc() resolves the real message text.
//  2. Blizzard: a live cell clears Fire and Freezing, then calls
//     Freezing.freeze(cell) twice -- a dry char ends with 3 + 3 Chill turns --
//     and an Inferno cell instead clears Inferno, zeroes cur/off and skips the
//     freeze.
//  3. Inferno: a live cell clears Fire/Freezing and either bows out to a
//     Blizzard cell or burns the cell; a flamable neighbour of a live cell
//     gets Fire seeded with 4, and a flamable live cell is destroyed (with the
//     no-op Dungeon.observe hook installed).
//  4. GooWarn: seed() only raises a cell (never lowers it) and unions it into
//     the area, while act()/evolve() decay the field by one and swap off/cur.
//  5. Bundle round-trips for all three blobs.
//
// INTERIOR CELLS: kCell is (4,4) of a 9x9 map. Level::buildFlagMaps() marks
// the outer border solid, so every test actor/target stays on interior cells;
// the sealed cases mark all 8 neighbours solid (PathFinder::NEIGHBOURS8), so
// Blob::evolve sees a single-cell area and off == cur - 1.
//
// FATAL PATHS (run as re-executed subprocesses, because spd::throwJavaException
// aborts and this build is -fno-exceptions):
//   * use(null) for all three blobs -- Java's NPE at the emitter call;
//   * Inferno::evolve over a flamable cell -- Dungeon::observe is a stub.
// The parent accepts any nonzero code except -1 and the two sentinels:
// Windows aborts can return negative NTSTATUS values such as 0xc0000409, so
// `rc > 0` would be wrong.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_string.h"
#include "compat/java_list.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blizzard.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Fire.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Freezing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/GooWarn.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Inferno.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Chill.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <unistd.h>
#endif

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace levels = spdn::levels;
namespace actors = spdn::actors;
namespace buffs = actors::buffs;
namespace blobs = actors::blobs;

const char* const kBlizzardName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Blizzard";
const char* const kInfernoName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Inferno";
const char* const kGooWarnName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.GooWarn";
const char* const kBlobName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Blob";
const char* const kFireName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Fire";
const char* const kFreezingName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Freezing";
const char* const kChillName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Chill";

const int32_t kWidth = 9;
// Interior cell (4,4) of a 9x9 map: far from the border Blob::evolve may
// reach.
const int32_t kCell = 4 + 4 * kWidth;

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const char* what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what);
		++g_failures;
	}
}

// A minimal concrete Level: Level itself is abstract (build/createMobs/
// createItems), exactly like Java.
class TestLevel : public levels::Level {
public:
	const char* javaClassName() const override {
		return "com.shatteredpixel.shatteredpixeldungeon.levels."
		       "TestWave23BlobsLevel";
	}

	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
};

// A plain Char: no sprite, no hero-only branches.
class TestChar : public actors::Char {
public:
	const char* javaClassName() const override {
		return "com.shatteredpixel.shatteredpixeldungeon.actors."
		       "TestWave23BlobsChar";
	}
	bool act() override { return false; }
};

// Test-only subclasses exposing the protected surface a Java test subclass
// could reach with reflection. The production classes keep evolve()/off
// protected.
class ProbeBlizzard : public blobs::Blizzard {
public:
	using blobs::Blizzard::evolve;
	using blobs::Blob::off;
};

class ProbeInferno : public blobs::Inferno {
public:
	using blobs::Inferno::evolve;
	using blobs::Blob::off;
};

class ProbeGooWarn : public blobs::GooWarn {
public:
	using blobs::GooWarn::evolve;
	using blobs::GooWarn::pos;
	using blobs::Blob::off;
};

struct WorldScope {
	spd::Ref<levels::Level> oldLevel;
	int32_t oldDepth;

	WorldScope()
		: oldLevel(spdn::Dungeon::level), oldDepth(spdn::Dungeon::depth) {
		actors::Actor::clear();
		spdn::Dungeon::level = nullptr;
		spdn::Dungeon::depth = 0;
	}

	~WorldScope() {
		actors::Actor::clear();
		spdn::Dungeon::level = oldLevel;
		spdn::Dungeon::depth = oldDepth;
	}
};

// Dungeon::observe() is a loud stub in this build; Inferno's destroy path
// installs this no-op through the documented test seam so the real
// `if (observe)` branch can run to completion.
void ignoreObserve() {}

struct ObserveScope {
	ObserveScope() { spdn::Dungeon::setObserveHookForTest(&ignoreObserve); }
	~ObserveScope() { spdn::Dungeon::setObserveHookForTest(nullptr); }
};

// An open 9x9 level installed as Dungeon.level. Actor::clear() also makes
// findChar() deterministic per case (and resets the scheduler clock).
spd::Ref<TestLevel> makeLevel() {
	actors::Actor::clear();
	const spd::Ref<TestLevel> level = spd::makeRef<TestLevel>();
	level->setSize(kWidth, kWidth);
	spdn::Dungeon::level = level;
	return level;
}

// Schedule a char on `cell`, with the given HP/HT.
spd::Ref<TestChar> makeChar(int32_t cell, int32_t hp = 100) {
	const spd::Ref<TestChar> ch = spd::makeRef<TestChar>();
	ch->pos = cell;
	ch->HT = hp;
	ch->HP = hp;
	actors::Actor::add(ch);
	return ch;
}

// Seal all 8 neighbours (PathFinder::NEIGHBOURS8) so Blob::evolve sees a
// single-cell area: count == 1 and off[cell] == cur[cell] - 1.
void sealNeighbours(const spd::Ref<TestLevel>& level) {
	for (int32_t dy = -1; dy <= 1; dy++) {
		for (int32_t dx = -1; dx <= 1; dx++) {
			if (dx == 0 && dy == 0) {
				continue;
			}
			level->solid[static_cast<size_t>(kCell + dx + dy * kWidth)] = 1;
		}
	}
}

// The identity/messages surface every Blob subclass shares.
template <class T>
void checkBlobIdentity(const char* javaName, int32_t expectedPriority) {
	T blob;

	check(std::strcmp(blob.javaClassName(), javaName) == 0,
	      "javaClassName is the dotted Java name");
	check(blob.isInstanceOf(javaName), "isInstanceOf own name");
	check(blob.isInstanceOf(kBlobName), "isInstanceOf Blob");
	check(!blob.isInstanceOf(kFireName), "is not Fire");
	check(blob.actPriority() == expectedPriority, "actPriority is Java's");

	const spd::String desc = blob.tileDesc();
	check(!desc.isEmpty(), "tileDesc is never Java's null");
	check(!desc.equals(spdn::messages::Messages::NO_TEXT_FOUND),
	      "tileDesc resolves the baked message text");
}

void testIdentity() {
	checkBlobIdentity<blobs::Blizzard>(kBlizzardName,
	                                   actors::Actor::BLOB_PRIO);
	checkBlobIdentity<blobs::Inferno>(kInfernoName,
	                                  actors::Actor::BLOB_PRIO);
	checkBlobIdentity<blobs::GooWarn>(kGooWarnName,
	                                  actors::Actor::MOB_PRIO + 1);
}

// Every blob's save format is Blob's (plus its own keys, none here), so one
// round-trip helper covers all three.
template <class T>
void checkBundleRoundTrip(const char* what) {
	WorldScope world;
	const spd::Ref<TestLevel> level = makeLevel();

	T blob;
	blob.seed(*level, kCell, 5);

	spd::Bundle bundle;
	blob.storeInBundle(bundle);

	T restored;
	restored.restoreFromBundle(bundle);

	check(restored.volume == 5, what);
	check(restored.cur.size() == static_cast<size_t>(level->length()),
	      "restore rebuilds the level-sized field");
	check(restored.cur[static_cast<size_t>(kCell)] == 5,
	      "restore reads the seeded amount");
	check(restored.off.size() == restored.cur.size(),
	      "restore rebuilds off");
}

void testBundleRoundTrips() {
	checkBundleRoundTrip<ProbeBlizzard>(
		"Blizzard round-trips through the Bundle");
	checkBundleRoundTrip<ProbeInferno>(
		"Inferno round-trips through the Bundle");
	checkBundleRoundTrip<ProbeGooWarn>(
		"GooWarn round-trips through the Bundle");
}

// ---------------------------------------------------------------------------
// Blizzard
// ---------------------------------------------------------------------------

void testBlizzardClearsFireFreezingAndFreezesTwice() {
	WorldScope world;
	const spd::Ref<TestLevel> level = makeLevel();
	sealNeighbours(level);

	const spd::Class* const fireClass = spd::findClass(kFireName);
	const spd::Class* const freezingClass = spd::findClass(kFreezingName);
	check(fireClass != nullptr && freezingClass != nullptr,
	      "Fire and Freezing are registered");
	if (fireClass == nullptr || freezingClass == nullptr) {
		return;
	}

	const spd::Ref<blobs::Fire> fire = spd::makeRef<blobs::Fire>();
	fire->seed(*level, kCell, 4);
	level->blobs.put(fireClass, spd::Ref<blobs::Blob>(fire));

	const spd::Ref<blobs::Freezing> freeze = spd::makeRef<blobs::Freezing>();
	freeze->seed(*level, kCell, 4);
	level->blobs.put(freezingClass, spd::Ref<blobs::Blob>(freeze));

	const spd::Ref<TestChar> ch = makeChar(kCell, 100);

	ProbeBlizzard blizzard;
	blizzard.seed(*level, kCell, 5);
	blizzard.evolve();

	check(fire->cur[static_cast<size_t>(kCell)] == 0,
	      "Blizzard clears Fire on its live cell");
	check(fire->volume == 0, "the Fire volume is consumed");
	check(freeze->cur[static_cast<size_t>(kCell)] == 0,
	      "Blizzard clears Freezing on its live cell");
	check(freeze->volume == 0, "the Freezing volume is consumed");

	const spd::Ref<buffs::Buff> chill = ch->buff(kChillName);
	check(chill != nullptr, "Blizzard freezes the char on its live cell");
	// Freezing.freeze runs twice: 3 turns on dry terrain, then 3 more.
	check(chill == nullptr || chill->cooldown() == 6.0f,
	      "freeze runs twice (3 + 3 Chill turns)");
}

void testBlizzardClearsInferno() {
	WorldScope world;
	const spd::Ref<TestLevel> level = makeLevel();
	sealNeighbours(level);

	const spd::Class* const fireClass = spd::findClass(kFireName);
	const spd::Class* const freezingClass = spd::findClass(kFreezingName);
	const spd::Class* const infernoClass = spd::findClass(kInfernoName);
	check(fireClass != nullptr && freezingClass != nullptr &&
	          infernoClass != nullptr,
	      "Fire, Freezing and Inferno are registered");
	if (fireClass == nullptr || freezingClass == nullptr ||
	    infernoClass == nullptr) {
		return;
	}

	const spd::Ref<blobs::Fire> fire = spd::makeRef<blobs::Fire>();
	fire->seed(*level, kCell, 4);
	level->blobs.put(fireClass, spd::Ref<blobs::Blob>(fire));

	const spd::Ref<blobs::Freezing> freeze = spd::makeRef<blobs::Freezing>();
	freeze->seed(*level, kCell, 4);
	level->blobs.put(freezingClass, spd::Ref<blobs::Blob>(freeze));

	const spd::Ref<blobs::Inferno> inferno = spd::makeRef<blobs::Inferno>();
	inferno->seed(*level, kCell, 5);
	level->blobs.put(infernoClass, spd::Ref<blobs::Blob>(inferno));

	const spd::Ref<TestChar> ch = makeChar(kCell, 100);

	ProbeBlizzard blizzard;
	blizzard.seed(*level, kCell, 5);
	blizzard.evolve();

	check(fire->cur[static_cast<size_t>(kCell)] == 0,
	      "the Inferno branch still clears Fire");
	check(freeze->cur[static_cast<size_t>(kCell)] == 0,
	      "the Inferno branch still clears Freezing");
	check(inferno->cur[static_cast<size_t>(kCell)] == 0,
	      "Blizzard clears the opposing Inferno cell");
	check(inferno->volume == 0, "the Inferno volume is consumed");
	check(blizzard.cur[static_cast<size_t>(kCell)] == 0,
	      "Blizzard zeroes its own cell");
	check(blizzard.off[static_cast<size_t>(kCell)] == 0,
	      "Blizzard zeroes its own off");
	check(ch->buff(kChillName) == nullptr,
	      "the Inferno branch skips the freeze");
}

// ---------------------------------------------------------------------------
// Inferno
// ---------------------------------------------------------------------------

void testInfernoClearsBlizzard() {
	WorldScope world;
	const spd::Ref<TestLevel> level = makeLevel();
	sealNeighbours(level);

	const spd::Class* const fireClass = spd::findClass(kFireName);
	const spd::Class* const freezingClass = spd::findClass(kFreezingName);
	const spd::Class* const blizzardClass = spd::findClass(kBlizzardName);
	check(fireClass != nullptr && freezingClass != nullptr &&
	          blizzardClass != nullptr,
	      "Fire, Freezing and Blizzard are registered");
	if (fireClass == nullptr || freezingClass == nullptr ||
	    blizzardClass == nullptr) {
		return;
	}

	const spd::Ref<blobs::Fire> fire = spd::makeRef<blobs::Fire>();
	fire->seed(*level, kCell, 4);
	level->blobs.put(fireClass, spd::Ref<blobs::Blob>(fire));

	const spd::Ref<blobs::Freezing> freeze = spd::makeRef<blobs::Freezing>();
	freeze->seed(*level, kCell, 4);
	level->blobs.put(freezingClass, spd::Ref<blobs::Blob>(freeze));

	const spd::Ref<blobs::Blizzard> blizzard =
		spd::makeRef<blobs::Blizzard>();
	blizzard->seed(*level, kCell, 5);
	level->blobs.put(blizzardClass, spd::Ref<blobs::Blob>(blizzard));

	ProbeInferno inferno;
	inferno.seed(*level, kCell, 5);
	inferno.evolve();

	check(fire->cur[static_cast<size_t>(kCell)] == 0,
	      "the Blizzard branch still clears Fire");
	check(freeze->cur[static_cast<size_t>(kCell)] == 0,
	      "the Blizzard branch still clears Freezing");
	check(blizzard->cur[static_cast<size_t>(kCell)] == 0,
	      "Inferno clears the opposing Blizzard cell");
	check(blizzard->volume == 0, "the Blizzard volume is consumed");
	check(inferno.cur[static_cast<size_t>(kCell)] == 0,
	      "Inferno zeroes its own cell");
	check(inferno.off[static_cast<size_t>(kCell)] == 0,
	      "Inferno zeroes its own off");
}

void testInfernoSeedsFire() {
	WorldScope world;
	const spd::Ref<TestLevel> level = makeLevel();

	const spd::Class* const fireClass = spd::findClass(kFireName);
	check(fireClass != nullptr, "Fire is registered");
	if (fireClass == nullptr) {
		return;
	}

	// The flamable cell is a neighbour of the live Inferno cell; the loop
	// reaches area.left - 1, so (3,4) is visited.
	const int32_t target = kCell - 1;
	level->flamable[static_cast<size_t>(target)] = 1;

	ProbeInferno inferno;
	inferno.seed(*level, kCell, 5);
	inferno.evolve();

	const spd::Ref<blobs::Blob> seeded = level->blobs.get(fireClass);
	check(seeded != nullptr, "Inferno seeds Fire next to a live cell");
	check(seeded == nullptr ||
	          seeded->cur[static_cast<size_t>(target)] == 4,
	      "the seeded Fire has 4 on the flamable cell");
	check(seeded == nullptr || seeded->volume == 4,
	      "the seeded Fire volume is 4");
}

void testInfernoBurnsFlamable() {
	const ObserveScope observe;
	WorldScope world;
	const spd::Ref<TestLevel> level = makeLevel();

	level->map[static_cast<size_t>(kCell)] = levels::Terrain::EMPTY;
	level->flamable[static_cast<size_t>(kCell)] = 1;

	ProbeInferno inferno;
	inferno.seed(*level, kCell, 5);
	inferno.evolve();

	check(level->map[static_cast<size_t>(kCell)] == levels::Terrain::EMBERS,
	      "a flamable live cell burns to embers");
}

// ---------------------------------------------------------------------------
// GooWarn
// ---------------------------------------------------------------------------

void testGooWarnSeed() {
	WorldScope world;
	const spd::Ref<TestLevel> level = makeLevel();

	ProbeGooWarn warn;
	check(warn.pos == 0, "Java's unused pos field starts at 0");

	warn.seed(*level, kCell, 5);
	check(warn.cur[static_cast<size_t>(kCell)] == 5,
	      "seed writes the amount");
	check(warn.volume == 5, "seed adds the amount to volume");
	check(warn.area.left == 4 && warn.area.right == 5 && warn.area.top == 4 &&
	          warn.area.bottom == 5,
	      "seed unions the cell into the area");

	warn.seed(*level, kCell, 3);
	check(warn.cur[static_cast<size_t>(kCell)] == 5,
	      "a lower seed never lowers the cell");
	check(warn.volume == 5, "a lower seed adds nothing");

	warn.seed(*level, kCell, 8);
	check(warn.cur[static_cast<size_t>(kCell)] == 8,
	      "a higher seed raises the cell to the amount");
	check(warn.volume == 8, "only the raised part is added");
}

void testGooWarnEvolve() {
	WorldScope world;
	const spd::Ref<TestLevel> level = makeLevel();

	ProbeGooWarn warn;
	warn.seed(*level, kCell, 8);

	check(warn.act(), "act() returns true");
	check(warn.cur[static_cast<size_t>(kCell)] == 7,
	      "act() swaps the decayed value into cur");
	check(warn.off[static_cast<size_t>(kCell)] == 8,
	      "act() keeps the old value in off");
	check(warn.volume == 7, "volume is the decayed field");

	check(warn.act(), "act() returns true again");
	check(warn.cur[static_cast<size_t>(kCell)] == 6,
	      "the second act() decays again");
	check(warn.off[static_cast<size_t>(kCell)] == 7,
	      "the second act() keeps the previous value in off");
	check(warn.volume == 6, "volume follows the second decay");
}

// ---------------------------------------------------------------------------
// Fatal cases: re-exec the binary as a child, only "the child died" passes.
// ---------------------------------------------------------------------------

void fatalBlizzardUseNull() {
	const spd::Ref<blobs::Blizzard> blob = spd::makeRef<blobs::Blizzard>();
	blob->use(nullptr);
}

void fatalInfernoUseNull() {
	const spd::Ref<blobs::Inferno> blob = spd::makeRef<blobs::Inferno>();
	blob->use(nullptr);
}

void fatalGooWarnUseNull() {
	const spd::Ref<blobs::GooWarn> blob = spd::makeRef<blobs::GooWarn>();
	blob->use(nullptr);
}

void fatalInfernoObserve() {
	const spd::Ref<TestLevel> level = spd::makeRef<TestLevel>();
	level->setSize(kWidth, kWidth);
	spdn::Dungeon::level = level;
	level->map[static_cast<size_t>(kCell)] = levels::Terrain::EMPTY;
	level->flamable[static_cast<size_t>(kCell)] = 1;

	ProbeInferno inferno;
	inferno.seed(*level, kCell, 5);
	inferno.evolve();  // destroy -> Dungeon::observe() stub aborts
}

struct Case {
	const char* name;
	void (*fn)();
};

const Case kFatalCases[] = {
	{"blizzard-use-null", fatalBlizzardUseNull},
	{"inferno-use-null", fatalInfernoUseNull},
	{"goowarn-use-null", fatalGooWarnUseNull},
	{"inferno-observe", fatalInfernoObserve},
};

std::string selfExePath() {
#if defined(_WIN32)
	char buf[MAX_PATH];
	DWORD n = GetModuleFileNameA(nullptr, buf, MAX_PATH);
	if (n == 0 || n >= MAX_PATH) return std::string();
	return std::string(buf, n);
#else
	char buf[4096];
	ssize_t n = readlink("/proc/self/exe", buf, sizeof(buf) - 1);
	if (n <= 0) return std::string();
	buf[n] = '\0';
	return std::string(buf, static_cast<size_t>(n));
#endif
}

const int kSurvived = 42;  // child walked into the case and lived: a BUG
const int kBadCase = 43;   // parent handed the child an unknown case

int runChild(const char* name) {
	for (const Case& c : kFatalCases) {
		if (std::string(c.name) == name) {
			std::fprintf(stderr, "fatal-case %s: entering\n", name);
			c.fn();
			// Reaching this means the "fatal" call was not fatal.
			std::fprintf(stderr, "fatal-case %s: SURVIVED, expected abort\n",
			             name);
			return kSurvived;
		}
	}
	std::fprintf(stderr, "fatal-case: no such case '%s'\n", name);
	return kBadCase;
}

int runParent(const std::string& exe) {
	int failures = 0;
	for (const Case& c : kFatalCases) {
		// Quote the exe path: the build dir may contain spaces.
		const std::string cmd = "\"" + exe + "\" " + c.name;
		const int rc = std::system(cmd.c_str());
		// Never `rc > 0`: a Windows abort can hand back a negative
		// NTSTATUS (0xc0000409). -1 is system()'s own "could not run".
		const bool died =
			rc != 0 && rc != -1 && rc != kSurvived && rc != kBadCase;
		std::printf("  %-28s -> child exit %d (%s)\n", c.name, rc,
		            died ? "aborted as expected" : "DID NOT ABORT");
		if (!died) ++failures;
	}
	return failures;
}

}  // namespace

int main(int argc, char** argv) {
	if (argc > 1) return runChild(argv[1]);

	testIdentity();
	testBundleRoundTrips();
	testBlizzardClearsFireFreezingAndFreezesTwice();
	testBlizzardClearsInferno();
	testInfernoClearsBlizzard();
	testInfernoSeedsFire();
	testInfernoBurnsFlamable();
	testGooWarnSeed();
	testGooWarnEvolve();

	const std::string exe = selfExePath();
	if (exe.empty()) {
		std::fprintf(stderr, "FAIL: cannot locate this binary for re-exec\n");
		return 1;
	}
	const int fatalFailures = runParent(exe);

	if (g_failures != 0 || fatalFailures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("test_wave23_blobs: all %d checks passed\n", g_checks);
	return 0;
}
