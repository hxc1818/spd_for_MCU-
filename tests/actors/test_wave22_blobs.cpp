// Headless test for the wave-22 blobs:
//   actors/blobs/Electricity, StormCloud, StenchGas, Regrowth.
//
// WHAT THIS PINS, and why each section would fail if someone "improved" the
// port:
//  1. Identity: javaClassName()/isInstanceOf() agree with the registry names,
//     the act priorities are Java's (Electricity keeps MOB_PRIO - 1, the rest
//     stay BLOB_PRIO), and tileDesc() resolves the real message text (Regrowth
//     has no tileDesc override in Java, so it keeps Blob's null -> empty).
//  2. Electricity: the recursive spread follows water only (NEIGHBOURS4), the
//     field keeps the source power, and the second pass applies the odd-field
//     shock. The damage draw is replayed from a seeded Random generator, so
//     the exact `round(Float(2 + scalingDepth/5f))` value is checked.
//  3. StormCloud: a live cell becomes water, a Fire blob on it is cleared, and
//     a FIERY char takes 1 + scalingDepth/5 damage (a non-fiery one does not).
//  4. StenchGas: evolve() diffuses the gas and prolongs Paralysis by
//     DURATION/5, the immunity skip leaves the char alone, and the FetidRat
//     quest-score branch cannot fire while FetidRat is unported.
//  5. Regrowth: EMPTY grows GRASS at cur <= 9 and HIGH_GRASS above it,
//     FURROWED_GRASS promotes to HIGH_GRASS, a char blocks the high grass and
//     gets Roots from off > 1, and an immune char gets no Roots.
//  6. Bundle round-trips for all four blobs.
//
// REGROWTH AND DUNGEON.OBSERVE: Regrowth.java wraps its whole growth loop in
// `if (volume > 0)` AND calls Dungeon.observe() at its end, and the port's
// observe() is a loud stub. The in-process growth tests therefore install the
// no-op Dungeon::setObserveHookForTest() seam (documented in Dungeon.h), so
// the real volume guard and growth loop run exactly as in the game. The stub
// itself is still covered as a fatal child case ("regrowth-observe"), which
// re-execs the binary and thus starts without the hook.
//
// FATAL PATHS (run as re-executed subprocesses, because spd::throwJavaException
// aborts and this build is -fno-exceptions):
//   * use(null) for all four blobs -- Java's NPE at the emitter call;
//   * Regrowth::evolve with a positive volume -- Dungeon::observe is a stub.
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
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Electricity.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Fire.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Regrowth.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/StenchGas.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/StormCloud.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Roots.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/watabou/utils/Random.h"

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
namespace watabou = spd::game::com::watabou::utils;

const char* const kElectricityName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Electricity";
const char* const kStormCloudName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.StormCloud";
const char* const kStenchGasName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.StenchGas";
const char* const kRegrowthName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Regrowth";
const char* const kBlobName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Blob";
const char* const kFireName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Fire";

const char* const kParalysisName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Paralysis";
const char* const kRootsName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Roots";

// Interior cell (4,4) of a 9x9 map: far from the border Blob::evolve may reach.
const int32_t kCell = 4 + 4 * 9;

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
		       "TestWave22BlobsLevel";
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
		       "TestWave22BlobsChar";
	}
	bool act() override { return false; }

	// Java-protected members a Java test subclass could reach with
	// reflection: Char's immunity set and property set.
	using Char::immunities;
	void addProperty(Property p) { properties_.add(p); }
};

// Test-only subclasses exposing the protected surface a Java test subclass
// could reach with reflection. The production classes keep evolve()/off
// protected.
class ProbeElectricity : public blobs::Electricity {
public:
	using blobs::Electricity::evolve;
	using blobs::Blob::off;
};

class ProbeStormCloud : public blobs::StormCloud {
public:
	using blobs::StormCloud::evolve;
	using blobs::Blob::off;
};

class ProbeStenchGas : public blobs::StenchGas {
public:
	using blobs::StenchGas::evolve;
	using blobs::Blob::off;
};

class ProbeRegrowth : public blobs::Regrowth {
public:
	using blobs::Regrowth::evolve;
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

// Dungeon::observe() is a loud stub in this build; Regrowth's growth tests
// install this no-op through the documented test seam so the real
// `if (volume > 0)` path can run to completion.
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
	level->setSize(9, 9);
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

// Seal the four orthogonal neighbours so Blob::evolve sees a single-cell
// area: count == 1 and off[cell] == cur[cell] - 1, independent of the
// mid-loop area growth. Regrowth's loop then visits only the centre.
void sealNeighbours(const spd::Ref<TestLevel>& level) {
	level->solid[static_cast<size_t>(kCell - 1)] = 1;
	level->solid[static_cast<size_t>(kCell + 1)] = 1;
	level->solid[static_cast<size_t>(kCell - 9)] = 1;
	level->solid[static_cast<size_t>(kCell + 9)] = 1;
}

// The identity/messages surface every Blob subclass shares.
template <class T>
void checkBlobIdentity(const char* javaName, int32_t expectedPriority,
                       bool hasTileDesc) {
	T blob;

	check(std::strcmp(blob.javaClassName(), javaName) == 0,
	      "javaClassName is the dotted Java name");
	check(blob.isInstanceOf(javaName), "isInstanceOf own name");
	check(blob.isInstanceOf(kBlobName), "isInstanceOf Blob");
	check(!blob.isInstanceOf(kFireName), "is not Fire");
	check(blob.actPriority() == expectedPriority, "actPriority is Java's");

	const spd::String desc = blob.tileDesc();
	if (hasTileDesc) {
		check(!desc.isEmpty(), "tileDesc is never Java's null");
		check(!desc.equals(spdn::messages::Messages::NO_TEXT_FOUND),
		      "tileDesc resolves the baked message text");
	} else {
		check(desc.isEmpty(),
		      "no tileDesc override keeps Blob's null (empty String)");
	}
}

void testIdentity() {
	checkBlobIdentity<blobs::Electricity>(
		kElectricityName, actors::Actor::MOB_PRIO - 1, true);
	checkBlobIdentity<blobs::StormCloud>(kStormCloudName,
	                                     actors::Actor::BLOB_PRIO, true);
	checkBlobIdentity<blobs::StenchGas>(kStenchGasName,
	                                    actors::Actor::BLOB_PRIO, true);
	checkBlobIdentity<blobs::Regrowth>(kRegrowthName,
	                                    actors::Actor::BLOB_PRIO, false);
}

// Every blob's save format is Blob's (plus its own keys, none here), so one
// round-trip helper covers all four.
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
	checkBundleRoundTrip<ProbeElectricity>(
		"Electricity round-trips through the Bundle");
	checkBundleRoundTrip<ProbeStormCloud>(
		"StormCloud round-trips through the Bundle");
	checkBundleRoundTrip<ProbeStenchGas>(
		"StenchGas round-trips through the Bundle");
	checkBundleRoundTrip<ProbeRegrowth>(
		"Regrowth round-trips through the Bundle");
}

// ---------------------------------------------------------------------------
// Electricity
// ---------------------------------------------------------------------------

void testElectricitySpreadsOverWater() {
	WorldScope world;
	const spd::Ref<TestLevel> level = makeLevel();
	spdn::Dungeon::depth = 5;

	// A plus of water around the centre; everything else is dry.
	level->water[static_cast<size_t>(kCell)] = 1;
	level->water[static_cast<size_t>(kCell - 1)] = 1;
	level->water[static_cast<size_t>(kCell + 1)] = 1;
	level->water[static_cast<size_t>(kCell - 9)] = 1;
	level->water[static_cast<size_t>(kCell + 9)] = 1;

	const spd::Ref<TestChar> ch = makeChar(kCell, 100);

	ProbeElectricity shock;
	shock.seed(*level, kCell, 4);  // even: no damage, deterministic
	shock.volume = 0;
	shock.evolve();

	check(shock.cur[static_cast<size_t>(kCell)] == 4,
	      "the source keeps its power");
	check(shock.cur[static_cast<size_t>(kCell - 1)] == 4,
	      "spreads left over water");
	check(shock.cur[static_cast<size_t>(kCell + 1)] == 4,
	      "spreads right over water");
	check(shock.cur[static_cast<size_t>(kCell - 9)] == 4,
	      "spreads up over water");
	check(shock.cur[static_cast<size_t>(kCell + 9)] == 4,
	      "spreads down over water");
	check(shock.cur[static_cast<size_t>(kCell - 2)] == 0,
	      "stops at dry terrain");

	check(shock.off[static_cast<size_t>(kCell)] == 3,
	      "the source decays by one");
	check(shock.off[static_cast<size_t>(kCell - 1)] == 3,
	      "each electrified water cell decays by one");
	check(shock.volume == 5 * 3,
	      "volume is the sum of the decayed field");

	const spd::Ref<buffs::Buff> para = ch->buff(kParalysisName);
	check(para != nullptr, "the shock prolongs Paralysis");
	check(para == nullptr || para->cooldown() == 4.0f,
	      "Paralysis gets the field power as duration");
	check(ch->paralysed == 1, "Paralysis counted itself on the char");
	check(ch->HP == 100, "an even field does not damage");
}

void testElectricityOddFieldDamage() {
	WorldScope world;
	const spd::Ref<TestLevel> level = makeLevel();
	spdn::Dungeon::depth = 0;

	const spd::Ref<TestChar> ch = makeChar(kCell, 100);

	// Replay the exact first draw evolve() will make: the damage is
	// round(Random.Float(2 + scalingDepth/5f)).
	const float maxDamage =
		2.0f + static_cast<float>(spdn::Dungeon::scalingDepth()) / 5.0f;
	const int64_t kSeed = 1234567;
	watabou::Random::pushGenerator(kSeed);
	const int32_t expectedDamage =
		spd::Math::round(watabou::Random::Float(maxDamage));
	watabou::Random::popGenerator();

	ProbeElectricity shock;
	shock.seed(*level, kCell, 5);  // odd: damages
	shock.volume = 0;
	watabou::Random::pushGenerator(kSeed);
	shock.evolve();
	watabou::Random::popGenerator();

	check(ch->HP == 100 - expectedDamage,
	      "an odd field deals the replayed Random.Float damage");
}

void testElectricityImmunity() {
	WorldScope world;
	const spd::Ref<TestLevel> level = makeLevel();
	const spd::Ref<TestChar> ch = makeChar(kCell, 100);
	ch->immunities.add(spd::String(kElectricityName));

	ProbeElectricity shock;
	shock.seed(*level, kCell, 5);
	shock.volume = 0;
	shock.evolve();

	check(ch->buff(kParalysisName) == nullptr,
	      "an immune char is not paralysed");
	check(ch->HP == 100, "an immune char takes no shock damage");
}

// ---------------------------------------------------------------------------
// StormCloud
// ---------------------------------------------------------------------------

void testStormCloudFloodsAndExtinguishesFire() {
	WorldScope world;
	const spd::Ref<TestLevel> level = makeLevel();
	spdn::Dungeon::depth = 5;

	level->map[static_cast<size_t>(kCell)] = levels::Terrain::EMPTY;

	const spd::Class* const fireClass = spd::findClass(kFireName);
	check(fireClass != nullptr, "Fire is registered");
	if (fireClass == nullptr) {
		return;
	}
	const spd::Ref<blobs::Fire> fire = spd::makeRef<blobs::Fire>();
	fire->seed(*level, kCell, 4);
	level->blobs.put(fireClass, spd::Ref<blobs::Blob>(fire));

	const spd::Ref<TestChar> fiery = makeChar(kCell, 100);
	fiery->addProperty(actors::Char::Property::FIERY);

	ProbeStormCloud cloud;
	cloud.seed(*level, kCell, 3);
	cloud.volume = 0;
	cloud.evolve();

	check(level->map[static_cast<size_t>(kCell)] == levels::Terrain::WATER,
	      "a live storm cell becomes water");
	check(fire->cur[static_cast<size_t>(kCell)] == 0,
	      "the storm zeroes the burning cell");
	check(fire->volume == 0, "the storm consumes the fire volume");
	check(fiery->HP == 100 - (1 + spdn::Dungeon::scalingDepth() / 5),
	      "a fiery char takes toxic-gas-like damage");
}

void testStormCloudLeavesNonFieryChar() {
	WorldScope world;
	const spd::Ref<TestLevel> level = makeLevel();
	spdn::Dungeon::depth = 5;

	const spd::Ref<TestChar> plain = makeChar(kCell, 100);

	ProbeStormCloud cloud;
	cloud.seed(*level, kCell, 3);
	cloud.volume = 0;
	cloud.evolve();

	check(plain->HP == 100, "a non-fiery char takes no storm damage");
}

// ---------------------------------------------------------------------------
// StenchGas
// ---------------------------------------------------------------------------

void testStenchGasParalysisAndDispersion() {
	WorldScope world;
	const spd::Ref<TestLevel> level = makeLevel();

	const spd::Ref<TestChar> ch = makeChar(kCell, 100);

	ProbeStenchGas gas;
	gas.seed(*level, kCell, 10);
	gas.volume = 0;
	gas.evolve();

	const spd::Ref<buffs::Buff> para = ch->buff(kParalysisName);
	check(para != nullptr, "StenchGas applies Paralysis");
	check(para == nullptr || para->cooldown() == 2.0f,
	      "Paralysis gets DURATION/5 turns");
	check(ch->paralysed == 1, "Paralysis counted itself on the char");

	// Dispersion is Blob::evolve's diffusion: the seeded cell spills into its
	// open neighbours before the per-cell effect runs.
	check(gas.off[static_cast<size_t>(kCell)] > 0,
	      "the seeded cell decays into off");
	check(gas.off[static_cast<size_t>(kCell - 1)] > 0,
	      "the gas disperses to the left neighbour");
	check(gas.off[static_cast<size_t>(kCell + 1)] > 0,
	      "the gas disperses to the right neighbour");

	// isImmune(this.getClass()): no second Paralysis.
	ch->immunities.add(spd::String(kStenchGasName));
	ProbeStenchGas immune;
	immune.seed(*level, kCell, 10);
	immune.volume = 0;
	immune.evolve();
	check(ch->paralysed == 1, "an immune char is not paralysed again");

	// FetidRat is unported, so fetidRatSpawned can never be true here.
	check(spdn::Statistics::questScores[0] == 0,
	      "the FetidRat quest penalty does not fire without a FetidRat");
}

// ---------------------------------------------------------------------------
// Regrowth
// ---------------------------------------------------------------------------

// Dungeon.observe() is a loud stub in this build; the no-op hook lets
// Regrowth::evolve's real `if (volume > 0)` path run to completion. See the
// file comment.
void testRegrowthGrowth() {
	const ObserveScope observe;
	{
		WorldScope world;
		const spd::Ref<TestLevel> level = makeLevel();
		sealNeighbours(level);
		level->map[static_cast<size_t>(kCell)] = levels::Terrain::EMPTY;

		ProbeRegrowth growth;
		growth.seed(*level, kCell, 6);  // off = 5, cur <= 9
		growth.evolve();

		check(growth.off[static_cast<size_t>(kCell)] == 5,
		      "the sealed cell decays by exactly one");
		check(level->map[static_cast<size_t>(kCell)] == levels::Terrain::GRASS,
		      "a low field grows plain grass");
	}
	{
		WorldScope world;
		const spd::Ref<TestLevel> level = makeLevel();
		sealNeighbours(level);
		level->map[static_cast<size_t>(kCell)] = levels::Terrain::EMPTY;

		ProbeRegrowth growth;
		growth.seed(*level, kCell, 10);  // cur > 9 and off = 9
		growth.evolve();

		check(level->map[static_cast<size_t>(kCell)] ==
		          levels::Terrain::HIGH_GRASS,
		      "a strong field with no char grows high grass");
	}
	{
		WorldScope world;
		const spd::Ref<TestLevel> level = makeLevel();
		sealNeighbours(level);
		level->map[static_cast<size_t>(kCell)] =
			levels::Terrain::FURROWED_GRASS;

		ProbeRegrowth growth;
		growth.seed(*level, kCell, 10);
		growth.evolve();

		check(level->map[static_cast<size_t>(kCell)] ==
		          levels::Terrain::HIGH_GRASS,
		      "furrowed grass promotes to high grass");
	}
}

void testRegrowthRoots() {
	const ObserveScope observe;
	{
		WorldScope world;
		const spd::Ref<TestLevel> level = makeLevel();
		sealNeighbours(level);
		level->map[static_cast<size_t>(kCell)] = levels::Terrain::EMPTY;
		const spd::Ref<TestChar> ch = makeChar(kCell, 100);

		ProbeRegrowth growth;
		growth.seed(*level, kCell, 10);  // off = 9 > 1
		growth.evolve();

		check(level->map[static_cast<size_t>(kCell)] == levels::Terrain::GRASS,
		      "a char blocks the high grass");
		check(ch->buff(kRootsName) != nullptr, "off > 1 roots the char");
		check(ch->rooted, "Roots set the rooted flag");
	}
	{
		WorldScope world;
		const spd::Ref<TestLevel> level = makeLevel();
		sealNeighbours(level);
		level->map[static_cast<size_t>(kCell)] = levels::Terrain::EMPTY;
		const spd::Ref<TestChar> ch = makeChar(kCell, 100);
		ch->immunities.add(spd::String(kRegrowthName));

		ProbeRegrowth growth;
		growth.seed(*level, kCell, 10);
		growth.evolve();

		check(ch->buff(kRootsName) == nullptr,
		      "an immune char is not rooted");
	}
}

// ---------------------------------------------------------------------------
// Fatal cases: re-exec the binary as a child, only "the child died" passes.
// ---------------------------------------------------------------------------

void fatalElectricityUseNull() {
	const spd::Ref<blobs::Electricity> blob =
		spd::makeRef<blobs::Electricity>();
	blob->use(nullptr);
}

void fatalStormCloudUseNull() {
	const spd::Ref<blobs::StormCloud> blob = spd::makeRef<blobs::StormCloud>();
	blob->use(nullptr);
}

void fatalStenchGasUseNull() {
	const spd::Ref<blobs::StenchGas> blob = spd::makeRef<blobs::StenchGas>();
	blob->use(nullptr);
}

void fatalRegrowthUseNull() {
	const spd::Ref<blobs::Regrowth> blob = spd::makeRef<blobs::Regrowth>();
	blob->use(nullptr);
}

void fatalRegrowthObserve() {
	const spd::Ref<TestLevel> level = spd::makeRef<TestLevel>();
	level->setSize(9, 9);
	spdn::Dungeon::level = level;
	level->map[static_cast<size_t>(kCell)] = levels::Terrain::EMPTY;

	ProbeRegrowth growth;
	growth.seed(*level, kCell, 10);
	growth.volume = 0;
	growth.evolve();  // volume > 0 -> Dungeon::observe() stub aborts
}

struct Case {
	const char* name;
	void (*fn)();
};

const Case kFatalCases[] = {
	{"electricity-use-null", fatalElectricityUseNull},
	{"stormcloud-use-null", fatalStormCloudUseNull},
	{"stenchgas-use-null", fatalStenchGasUseNull},
	{"regrowth-use-null", fatalRegrowthUseNull},
	{"regrowth-observe", fatalRegrowthObserve},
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
	testElectricitySpreadsOverWater();
	testElectricityOddFieldDamage();
	testElectricityImmunity();
	testStormCloudFloodsAndExtinguishesFire();
	testStormCloudLeavesNonFieryChar();
	testStenchGasParalysisAndDispersion();
	testRegrowthGrowth();
	testRegrowthRoots();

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
	std::printf("test_wave22_blobs: all %d checks passed\n", g_checks);
	return 0;
}
