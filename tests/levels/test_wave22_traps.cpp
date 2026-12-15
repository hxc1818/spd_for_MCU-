// Headless test for the wave-22 traps:
//   levels/traps/ChillingTrap, FrostTrap, CorrosionTrap, ConfusionTrap.
//
// WHAT THIS PINS
//   * each trap's instance-initializer data: color and shape;
//   * class identity: javaClassName(), isInstanceOf() (own name, Trap, and
//     not a Mob) and the messageClass() chain linked onto Trap's;
//   * the Messages text: name() and desc() resolve for every trap;
//   * registry construction AND a registry round-trip for all four names
//     (each .cpp registers itself, so the generated registry has no stub for
//     them): factory() -> set(pos) -> storeInBundle -> fresh factory() ->
//     restoreFromBundle -> pos survives;
//   * the base Trap bundle round-trip (pos/visible/active) for each trap;
//   * ChillingTrap::activate() on a Mob standing on the trap cell: Freezing is
//     seeded with 10 on all nine non-solid neighbours (volume 90), the blob is
//     scheduled, the Mob gets the hazard tracker, and one evolve of the blob
//     applies Chill; on an edge-interior cell the five solid neighbours are
//     skipped (volume 40);
//   * FrostTrap::activate(): the distance-2 flood seeds Freezing with 20 on
//     every reachable cell (25 cells on the open 7x7 interior, volume 500),
//     the Mob gets the hazard tracker, and one evolve chills both the Mob on
//     the trap cell and one two cells away;
//   * CorrosionTrap::activate(): CorrosiveGas is seeded with
//     80 + 5*scalingDepth() (85 at depth 1), setStrength stores
//     1 + scalingDepth/4 under the "strength" save key, the Mob gets the
//     hazard tracker, and one evolve applies Corrosion;
//   * ConfusionTrap::activate(): ConfusionGas is seeded with
//     300 + 20*scalingDepth() (320 at depth 1), the Mob gets the hazard
//     tracker, and one evolve applies Vertigo.
//
// Every map is 7x7 and every actor/target sits on an interior cell
// (1 <= x,y <= 5): Level::buildFlagMaps() makes the border solid and
// insideMap() excludes it.
//
// FATAL PATHS (run as re-executed subprocesses, because spd::throwJavaException
// aborts and this build is -fno-exceptions):
//   * each trap's activate() with Dungeon.level == null (Java's NPE).
//   A child that walks into a "fatal" case and survives returns the sentinel
//   42, so "the fatal call is missing" is distinguishable from "the child
//   crashed as expected". The parent accepts any nonzero code except -1 and
//   the two sentinels: Windows aborts can return negative NTSTATUS values
//   such as 0xc0000409, so `rc > 0` would be wrong.
//
// No gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

#include "compat/compat.h"
#include "compat/java_string.h"
#include "compat/java_list.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Rat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/ChillingTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/ConfusionTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/CorrosionTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/FrostTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/Trap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/watabou/utils/PathFinder.h"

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
namespace traps = levels::traps;
namespace actors = spdn::actors;
namespace mobs = actors::mobs;
namespace blobs = actors::blobs;

const char* const kTrapName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.Trap";
const char* const kChillingName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.ChillingTrap";
const char* const kFrostName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.FrostTrap";
const char* const kCorrosionName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.CorrosionTrap";
const char* const kConfusionName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.ConfusionTrap";
const char* const kMobName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Mob";

const char* const kHazard =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.Trap$"
	"HazardAssistTracker";
const char* const kChill =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Chill";
const char* const kCorrosion =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Corrosion";
const char* const kVertigo =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Vertigo";
const char* const kFreezing =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Freezing";
const char* const kCorrosiveGas =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.CorrosiveGas";
const char* const kConfusionGas =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.ConfusionGas";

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
		       "TestWave22TrapsLevel";
	}

	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
};

// Saves/restores the Dungeon statics every case touches. Actor::clear() also
// makes findChar() deterministic per case.
struct WorldScope {
	spd::Ref<levels::Level> oldLevel;
	spd::Ref<spdn::actors::hero::Hero> oldHero;
	int32_t oldDepth;

	WorldScope()
	    : oldLevel(spdn::Dungeon::level),
	      oldHero(spdn::Dungeon::hero),
	      oldDepth(spdn::Dungeon::depth) {
		actors::Actor::clear();
		spdn::Dungeon::level = nullptr;
		spdn::Dungeon::hero = nullptr;
		spdn::Dungeon::depth = 1;
	}

	~WorldScope() {
		actors::Actor::clear();
		spdn::Dungeon::level = oldLevel;
		spdn::Dungeon::hero = oldHero;
		spdn::Dungeon::depth = oldDepth;
	}
};

// An all-floor level installed as Dungeon.level. buildFlagMaps() gives the
// passable/solid arrays PathFinder and the trap solid gates read (the map
// borders become solid, as in Java). Default 7x7 so every interior cell is
// valid; actors/targets must stay at 1 <= x,y <= w-2.
spd::Ref<TestLevel> installLevel(int w = 7, int h = 7) {
	const spd::Ref<TestLevel> level = spd::makeRef<TestLevel>();
	level->setSize(w, h);
	for (int32_t& tile : level->map) {
		tile = levels::Terrain::EMPTY;
	}
	level->buildFlagMaps();
	spdn::Dungeon::level = level;
	return level;
}

spd::Ref<mobs::Rat> addRat(int pos, int hp = 100) {
	const spd::Ref<mobs::Rat> rat = spd::makeRef<mobs::Rat>();
	rat->pos = pos;
	rat->HP = hp;
	rat->HT = hp;
	actors::Actor::add(rat);
	return rat;
}

// The identity/messages surface every Trap subclass shares.
template <class T>
void checkTrapIdentity(const char* javaName, const char* displayName) {
	T trap;

	check(std::strcmp(trap.javaClassName(), javaName) == 0,
	      "javaClassName is the dotted Java name");
	check(trap.isInstanceOf(javaName), "isInstanceOf own name");
	check(trap.isInstanceOf(kTrapName), "isInstanceOf Trap");
	check(!trap.isInstanceOf(kMobName), "a trap is not a Mob");

	const spdn::messages::MessageClass* const chain = trap.messageClass();
	check(chain != nullptr && std::strcmp(chain->name, javaName) == 0,
	      "messageClass starts at the trap's own name");
	check(chain != nullptr && chain->superclass != nullptr &&
	          std::strcmp(chain->superclass->name, kTrapName) == 0,
	      "messageClass links onto Trap");

	const spd::String name = trap.name();
	check(name.equals(displayName), "name() resolves through Messages");

	const spd::String desc = trap.desc();
	check(!desc.isEmpty() &&
	          !desc.equals(spdn::messages::Messages::NO_TEXT_FOUND),
	      "desc() resolves through Messages");
}

// The base Trap save keys (pos/visible/active) survive a bundle round-trip.
template <class T>
void checkBundleRoundTrip() {
	T source;
	source.set(23);
	source.visible = true;
	source.active = false;

	spd::Bundle bundle;
	source.storeInBundle(bundle);

	T restored;
	restored.restoreFromBundle(bundle);
	check(restored.pos == 23, "bundle restores pos");
	check(restored.visible, "bundle restores visible");
	check(!restored.active, "bundle restores active");
}

// Registry round-trip: the name resolves, the factory constructs the right
// class, and state stored through one instance restores through a fresh one.
void checkRegistryRoundTrip(const char* javaName) {
	spd::Class* const cls = spd::findClass(javaName);
	check(cls != nullptr, "the trap class is registered by hand");
	if (cls == nullptr) return;

	const std::unique_ptr<spd::Bundlable> obj(cls->factory());
	check(obj != nullptr, "the registered factory constructs");
	if (!obj) return;
	check(std::strcmp(obj->javaClassName(), javaName) == 0,
	      "the constructed object keeps its Java name");

	traps::Trap* const trap = static_cast<traps::Trap*>(obj.get());
	trap->set(31);

	spd::Bundle saved;
	obj->storeInBundle(saved);

	const std::unique_ptr<spd::Bundlable> restored(cls->factory());
	restored->restoreFromBundle(saved);
	check(std::strcmp(restored->javaClassName(), javaName) == 0,
	      "the restored object keeps its Java name");
	check(static_cast<traps::Trap*>(restored.get())->pos == 31,
	      "the registry round-trip restores pos");
}

void testIdentityAndRegistry() {
	checkTrapIdentity<traps::ChillingTrap>(kChillingName, "chilling trap");
	checkTrapIdentity<traps::FrostTrap>(kFrostName, "frost trap");
	checkTrapIdentity<traps::CorrosionTrap>(kCorrosionName,
	                                       "corrosive gas trap");
	checkTrapIdentity<traps::ConfusionTrap>(kConfusionName,
	                                       "confusion gas trap");

	checkRegistryRoundTrip(kChillingName);
	checkRegistryRoundTrip(kFrostName);
	checkRegistryRoundTrip(kCorrosionName);
	checkRegistryRoundTrip(kConfusionName);
}

void testBundleRoundTrips() {
	checkBundleRoundTrip<traps::ChillingTrap>();
	checkBundleRoundTrip<traps::FrostTrap>();
	checkBundleRoundTrip<traps::CorrosionTrap>();
	checkBundleRoundTrip<traps::ConfusionTrap>();
}

void testChillingTrap() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel();

	traps::ChillingTrap fields;
	check(fields.color == traps::Trap::WHITE, "ChillingTrap color is WHITE");
	check(fields.shape == traps::Trap::DOTS, "ChillingTrap shape is DOTS");

	const spd::Ref<traps::ChillingTrap> trap =
		spd::makeRef<traps::ChillingTrap>();
	trap->set(24);  // (3,3)

	const spd::Ref<mobs::Rat> rat = addRat(24);

	trap->activate();

	spd::Class* const freezingClass = spd::findClass(kFreezing);
	check(freezingClass != nullptr, "Freezing is registered");
	if (freezingClass == nullptr) return;

	const spd::Ref<blobs::Blob> freezing = level->blobs.get(freezingClass);
	check(freezing != nullptr, "ChillingTrap seeds a Freezing blob");
	if (freezing == nullptr) return;

	check(freezing->cur[24] == 10, "the trap cell is seeded with 10");
	check(freezing->cur[16] == 10, "a diagonal neighbour is seeded with 10");
	check(freezing->cur[32] == 10, "another neighbour is seeded with 10");
	check(freezing->volume == 9 * 10, "nine non-solid neighbours at 10");
	check(rat->buff(kHazard) != nullptr,
	      "a Mob on a seeded cell gets the hazard tracker");

	// One evolve of the seeded blob freezes the Mob standing in the gas.
	freezing->act();
	check(rat->buff(kChill) != nullptr,
	      "evolving Freezing applies Chill to the Mob");
}

// A trap on an edge-interior cell still respects the solid border: half of its
// NEIGHBOURS9 are walls, so only the four passable cells are seeded.
void testChillingTrapSolidGate() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel();

	const spd::Ref<traps::ChillingTrap> trap =
		spd::makeRef<traps::ChillingTrap>();
	trap->set(8);  // (1,1)

	trap->activate();

	spd::Class* const freezingClass = spd::findClass(kFreezing);
	check(freezingClass != nullptr, "Freezing is registered");
	if (freezingClass == nullptr) return;

	const spd::Ref<blobs::Blob> freezing = level->blobs.get(freezingClass);
	check(freezing != nullptr, "the edge trap still seeds Freezing");
	if (freezing == nullptr) return;

	check(freezing->cur[0] == 0, "a solid neighbour is not seeded");
	check(freezing->cur[7] == 0, "a solid neighbour is not seeded");
	check(freezing->cur[8] == 10, "the trap cell itself is seeded");
	check(freezing->volume == 4 * 10,
	      "only the four non-solid neighbours are seeded");
}

void testFrostTrap() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel();

	traps::FrostTrap fields;
	check(fields.color == traps::Trap::WHITE, "FrostTrap color is WHITE");
	check(fields.shape == traps::Trap::STARS, "FrostTrap shape is STARS");

	const spd::Ref<traps::FrostTrap> trap = spd::makeRef<traps::FrostTrap>();
	trap->set(24);  // (3,3)

	const spd::Ref<mobs::Rat> centerRat = addRat(24);
	const spd::Ref<mobs::Rat> outerRat = addRat(40);  // (5,5), two steps away

	trap->activate();

	// limit 2 keeps exactly the cells at Chebyshev distance <= 2.
	const std::vector<int32_t>& distance =
		spd::game::com::watabou::utils::PathFinder::distance;
	check(distance[24] == 0, "the trap cell is at distance 0");
	check(distance[40] == 2, "a diagonal cell two steps away is at distance 2");
	check(distance[0] == spd::Integer::MAX_VALUE,
	      "the solid border is unreachable");

	spd::Class* const freezingClass = spd::findClass(kFreezing);
	check(freezingClass != nullptr, "Freezing is registered");
	if (freezingClass == nullptr) return;

	const spd::Ref<blobs::Blob> freezing = level->blobs.get(freezingClass);
	check(freezing != nullptr, "FrostTrap seeds a Freezing blob");
	if (freezing == nullptr) return;

	check(freezing->cur[24] == 20, "the trap cell is seeded with 20");
	check(freezing->cur[40] == 20, "the far cell is seeded with 20");
	check(freezing->volume == 25 * 20,
	      "all 25 cells within distance 2 are seeded with 20");
	check(centerRat->buff(kHazard) != nullptr,
	      "a Mob on a seeded cell gets the hazard tracker");
	check(outerRat->buff(kHazard) != nullptr,
	      "a Mob two cells away also gets the hazard tracker");

	freezing->act();
	check(centerRat->buff(kChill) != nullptr,
	      "evolving Freezing chills the Mob on the trap cell");
	check(outerRat->buff(kChill) != nullptr,
	      "evolving Freezing chills the Mob two cells away");
}

void testCorrosionTrap() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel();

	traps::CorrosionTrap fields;
	check(fields.color == traps::Trap::GREY, "CorrosionTrap color is GREY");
	check(fields.shape == traps::Trap::GRILL, "CorrosionTrap shape is GRILL");

	const spd::Ref<traps::CorrosionTrap> trap =
		spd::makeRef<traps::CorrosionTrap>();
	trap->set(24);  // (3,3)

	const spd::Ref<mobs::Rat> rat = addRat(24);

	trap->activate();

	spd::Class* const gasClass = spd::findClass(kCorrosiveGas);
	check(gasClass != nullptr, "CorrosiveGas is registered");
	if (gasClass == nullptr) return;

	const spd::Ref<blobs::Blob> gas = level->blobs.get(gasClass);
	check(gas != nullptr, "CorrosionTrap seeds a CorrosiveGas blob");
	if (gas == nullptr) return;

	// scalingDepth() is Dungeon.depth here: 1.
	check(gas->cur[24] == 80 + 5 * 1, "the gas amount is 80 + 5*scalingDepth");
	check(gas->volume == 85, "the seeded volume matches the amount");
	check(rat->buff(kHazard) != nullptr,
	      "CorrosionTrap gives a Mob the hazard tracker");

	// setStrength() is private state; its save key is the observable form.
	spd::Bundle gasBundle;
	gas->storeInBundle(gasBundle);
	check(gasBundle.getInt("strength") == 1 + 1 / 4,
	      "setStrength stored 1 + scalingDepth/4");

	gas->act();
	check(rat->buff(kCorrosion) != nullptr,
	      "evolving CorrosiveGas applies Corrosion");
}

void testConfusionTrap() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel();

	traps::ConfusionTrap fields;
	check(fields.color == traps::Trap::TEAL, "ConfusionTrap color is TEAL");
	check(fields.shape == traps::Trap::GRILL,
	      "ConfusionTrap shape is GRILL");

	const spd::Ref<traps::ConfusionTrap> trap =
		spd::makeRef<traps::ConfusionTrap>();
	trap->set(24);  // (3,3)

	const spd::Ref<mobs::Rat> rat = addRat(24);

	trap->activate();

	spd::Class* const gasClass = spd::findClass(kConfusionGas);
	check(gasClass != nullptr, "ConfusionGas is registered");
	if (gasClass == nullptr) return;

	const spd::Ref<blobs::Blob> gas = level->blobs.get(gasClass);
	check(gas != nullptr, "ConfusionTrap seeds a ConfusionGas blob");
	if (gas == nullptr) return;

	// scalingDepth() is Dungeon.depth here: 1.
	check(gas->cur[24] == 300 + 20 * 1,
	      "the gas amount is 300 + 20*scalingDepth");
	check(gas->volume == 320, "the seeded volume matches the amount");
	check(rat->buff(kHazard) != nullptr,
	      "ConfusionTrap gives a Mob the hazard tracker");

	gas->act();
	check(rat->buff(kVertigo) != nullptr,
	      "evolving ConfusionGas applies Vertigo");
}

// ---------------------------------------------------------------------------
// Fatal cases: re-exec the binary as a child, only "the child died" passes.
// ---------------------------------------------------------------------------

void fatalChillingNullLevel() {
	spdn::Dungeon::level = nullptr;
	const spd::Ref<traps::ChillingTrap> trap =
		spd::makeRef<traps::ChillingTrap>();
	trap->activate();
}

void fatalFrostNullLevel() {
	spdn::Dungeon::level = nullptr;
	const spd::Ref<traps::FrostTrap> trap = spd::makeRef<traps::FrostTrap>();
	trap->activate();
}

void fatalCorrosionNullLevel() {
	spdn::Dungeon::level = nullptr;
	const spd::Ref<traps::CorrosionTrap> trap =
		spd::makeRef<traps::CorrosionTrap>();
	trap->activate();
}

void fatalConfusionNullLevel() {
	spdn::Dungeon::level = nullptr;
	const spd::Ref<traps::ConfusionTrap> trap =
		spd::makeRef<traps::ConfusionTrap>();
	trap->activate();
}

struct Case {
	const char* name;
	void (*fn)();
};

const Case kFatalCases[] = {
	{"chilling-null-level", fatalChillingNullLevel},
	{"frost-null-level", fatalFrostNullLevel},
	{"corrosion-null-level", fatalCorrosionNullLevel},
	{"confusion-null-level", fatalConfusionNullLevel},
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

	testIdentityAndRegistry();
	testBundleRoundTrips();
	testChillingTrap();
	testChillingTrapSolidGate();
	testFrostTrap();
	testCorrosionTrap();
	testConfusionTrap();

	const std::string exe = selfExePath();
	if (exe.empty()) {
		std::fprintf(stderr, "FAIL: cannot locate this binary for re-exec\n");
		return 1;
	}
	const int fatalFailures = runParent(exe);

	if (g_failures != 0 || fatalFailures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures,
		             g_checks);
		return 1;
	}
	std::printf("test_wave22_traps: all %d checks passed\n", g_checks);
	return 0;
}
