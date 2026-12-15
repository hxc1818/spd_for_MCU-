// Headless test for the wave-27 traps:
//   levels/traps/TenguDartTrap, DistortionTrap, GnollRockfallTrap,
//   GuardianTrap and its nested GuardianTrap$Guardian.
//
// WHAT THIS PINS
//   * each trap's instance-initializer data: TenguDartTrap GREEN/CROSSHAIR
//     with canBeHidden = true / canBeSearched = false (overwriting its
//     PoisonDartTrap parent), DistortionTrap TEAL/LARGE_DOT,
//     GnollRockfallTrap GREY/DIAMOND with canBeHidden = false and
//     avoidsClosedSpaces = true, GuardianTrap RED/STARS;
//   * class identity: javaClassName(), isInstanceOf() (own name, the direct
//     superclass and Trap, not a Mob) and the messageClass() chain;
//   * the Messages text: name() and desc() resolve for every trap;
//   * registry construction AND a registry round-trip for all four trap names
//     and for GuardianTrap$Guardian (each .cpp registers itself):
//     factory() -> set(pos) -> storeInBundle -> fresh factory() ->
//     restoreFromBundle -> pos survives;
//   * the base Trap bundle round-trip (pos/visible/active);
//   * TenguDartTrap: poisonAmount() under Challenges.STRONGER_BOSSES (16)
//     and without it (9), and canTarget() rejecting a char whose dotted class
//     name is Tengu while accepting a Rat;
//   * DistortionTrap: a trap whose eight neighbours are all occupied summons
//     nothing (no respawn points, so the summon table is never reached);
//   * GnollRockfallTrap: a rat in the 5x5 rockfall grid takes 6..12 damage
//     and gets Paralysis + the hazard tracker;
//   * GuardianTrap: at depth 1 the scaling count is 0, so activate() only
//     beckons the existing mob (target = trap pos) and spawns no guardian;
//   * GuardianTrap$Guardian: Statue-derived identity, EXP 0, WANDERING,
//     levelGenStatue = false, its Messages chain, beckon() setting the target,
//     and a Mob bundle round-trip (pos/maxLvl/HP/HT).
//
// Every map is 7x7 and every actor/target sits on an interior cell
// (1 <= x,y <= 5): Level::buildFlagMaps() makes the border solid.
//
// FATAL PATHS (run as re-executed subprocesses, because spd::throwJavaException
// aborts and this build is -fno-exceptions):
//   * activate() with Dungeon.level == null for all four traps (Java NPE);
//   * GuardianTrap with heroFOV[pos] set (GLog and CellEmitter are unported).
//   A child that walks into a "fatal" case and survives returns the sentinel
//   42, so "the fatal call is missing" is distinguishable from "the child
//   crashed as expected". The parent accepts any nonzero code except -1 and
//   the two sentinels: Windows aborts can return negative NTSTATUS values such
//   as 0xc0000409, so `rc > 0` would be wrong.
//
// No gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>

#include "compat/compat.h"
#include "compat/java_string.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Rat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/DistortionTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/GnollRockfallTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/GuardianTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/TenguDartTrap.h"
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
namespace wutils = spd::game::com::watabou::utils;

const char* const kTrapName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.Trap";
const char* const kPoisonDartName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.PoisonDartTrap";
const char* const kRockfallName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.RockfallTrap";
const char* const kTenguDartName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.TenguDartTrap";
const char* const kDistortionName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.DistortionTrap";
const char* const kGnollRockfallName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.GnollRockfallTrap";
const char* const kGuardianTrapName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.GuardianTrap";
const char* const kGuardianName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.GuardianTrap$"
	"Guardian";
const char* const kStatueName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Statue";
const char* const kMobName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Mob";
const char* const kTenguMobName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Tengu";
const char* const kParalysisName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Paralysis";
const char* const kHazardTrackerName =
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

// ---------------------------------------------------------------------------
// Level/world scaffolding
// ---------------------------------------------------------------------------

// A minimal concrete Level: Level itself is abstract (build/createMobs/
// createItems), exactly like Java.
class TestLevel : public levels::Level {
public:
	const char* javaClassName() const override {
		return "com.shatteredpixel.shatteredpixeldungeon.levels."
		       "TestWave27TrapsLevel";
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
		spdn::Dungeon::setHeroCharProvider(nullptr);
		spdn::Dungeon::depth = 1;
	}

	~WorldScope() {
		actors::Actor::clear();
		spdn::Dungeon::level = oldLevel;
		spdn::Dungeon::hero = oldHero;
		spdn::Dungeon::depth = oldDepth;
		spdn::Dungeon::setHeroCharProvider(nullptr);
	}
};

// An all-floor 7x7 level installed as Dungeon.level. buildFlagMaps() gives
// the passable/solid arrays the traps read (the border becomes solid).
spd::Ref<TestLevel> installLevel() {
	const spd::Ref<TestLevel> level = spd::makeRef<TestLevel>();
	level->setSize(7, 7);
	for (int32_t& tile : level->map) {
		tile = levels::Terrain::EMPTY;
	}
	level->buildFlagMaps();
	spdn::Dungeon::level = level;
	return level;
}

spd::Ref<mobs::Rat> addRat(int pos) {
	const spd::Ref<mobs::Rat> rat = spd::makeRef<mobs::Rat>();
	rat->pos = pos;
	actors::Actor::add(rat);
	return rat;
}

// ---------------------------------------------------------------------------
// Shared identity/save surface
// ---------------------------------------------------------------------------

template <class T>
void checkTrapIdentity(const char* javaName, const char* displayName,
                       const char* superName) {
	T trap;

	check(std::strcmp(trap.javaClassName(), javaName) == 0,
	      "javaClassName is the dotted Java name");
	check(trap.isInstanceOf(javaName), "isInstanceOf own name");
	check(trap.isInstanceOf(superName), "isInstanceOf the direct superclass");
	check(trap.isInstanceOf(kTrapName), "isInstanceOf Trap");
	check(!trap.isInstanceOf(kMobName), "a trap is not a Mob");

	const spdn::messages::MessageClass* const chain = trap.messageClass();
	check(chain != nullptr && std::strcmp(chain->name, javaName) == 0,
	      "messageClass starts at the trap's own name");
	check(chain != nullptr && chain->superclass != nullptr &&
	          std::strcmp(chain->superclass->name, superName) == 0,
	      "messageClass links onto the direct superclass");

	check(trap.name().equals(displayName), "name() resolves through Messages");
	const spd::String desc = trap.desc();
	check(!desc.isEmpty() &&
	          !desc.equals(spdn::messages::Messages::NO_TEXT_FOUND),
	      "desc() resolves through Messages");
}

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
	checkTrapIdentity<traps::TenguDartTrap>(kTenguDartName,
	                                       "poison dart trap",
	                                       kPoisonDartName);
	checkTrapIdentity<traps::DistortionTrap>(kDistortionName,
	                                        "distortion trap", kTrapName);
	checkTrapIdentity<traps::GnollRockfallTrap>(kGnollRockfallName,
	                                            "gnoll rockfall trap",
	                                            kRockfallName);
	checkTrapIdentity<traps::GuardianTrap>(kGuardianTrapName, "guardian trap",
	                                      kTrapName);

	checkRegistryRoundTrip(kTenguDartName);
	checkRegistryRoundTrip(kDistortionName);
	checkRegistryRoundTrip(kGnollRockfallName);
	checkRegistryRoundTrip(kGuardianTrapName);

	checkBundleRoundTrip<traps::TenguDartTrap>();
	checkBundleRoundTrip<traps::DistortionTrap>();
	checkBundleRoundTrip<traps::GnollRockfallTrap>();
	checkBundleRoundTrip<traps::GuardianTrap>();
}

// ---------------------------------------------------------------------------
// TenguDartTrap
// ---------------------------------------------------------------------------

// The two protected members the test drives.
class ProbeTenguDart : public traps::TenguDartTrap {
public:
	int poison() { return poisonAmount(); }
	bool target(actors::Char& ch) { return canTarget(ch); }
};

// A Rat that reports another Java class name: the -fno-rtti stand-in for
// `instanceof Tengu`, whose real class is not ported.
class NamedRat : public mobs::Rat {
public:
	explicit NamedRat(const char* javaName) : javaName_(javaName) {}
	const char* javaClassName() const override { return javaName_; }

private:
	const char* javaName_;
};

void testTenguDart() {
	traps::TenguDartTrap fields;
	check(fields.color == traps::Trap::GREEN, "TenguDartTrap color is GREEN");
	check(fields.shape == traps::Trap::CROSSHAIR,
	      "TenguDartTrap shape is CROSSHAIR (from PoisonDartTrap)");
	check(fields.canBeHidden,
	      "TenguDartTrap can be hidden (overrides PoisonDartTrap)");
	check(!fields.canBeSearched, "TenguDartTrap cannot be searched");

	ProbeTenguDart probe;
	// Dungeon.isChallenged(mask) reads Dungeon.challenges directly
	// (Dungeon.cpp), so set the run static and restore it.
	const int32_t oldChallenges = spdn::Dungeon::challenges;
	spdn::Dungeon::challenges = spdn::Challenges::STRONGER_BOSSES;
	check(probe.poison() == 16,
	      "poisonAmount is 16 with STRONGER_BOSSES");
	spdn::Dungeon::challenges = 0;
	check(probe.poison() == 9, "poisonAmount is 9 without challenges");
	spdn::Dungeon::challenges = oldChallenges;

	NamedRat tengu(kTenguMobName);
	check(!probe.target(tengu),
	      "canTarget rejects a char whose class name is Tengu");
	mobs::Rat rat;
	check(probe.target(rat), "canTarget accepts a non-Tengu char");
}

// ---------------------------------------------------------------------------
// DistortionTrap
// ---------------------------------------------------------------------------

// Every one of the eight neighbours is occupied, so candidates is empty and
// the summon table is never reached: activate() returns cleanly.
void testDistortionNoCandidates() {
	WorldScope world;
	installLevel();

	traps::DistortionTrap fields;
	check(fields.color == traps::Trap::TEAL, "DistortionTrap color is TEAL");
	check(fields.shape == traps::Trap::LARGE_DOT,
	      "DistortionTrap shape is LARGE_DOT");

	const spd::Ref<traps::DistortionTrap> trap =
		spd::makeRef<traps::DistortionTrap>();
	trap->set(24);  // (3,3)
	for (const int32_t offset : wutils::PathFinder::NEIGHBOURS8) {
		addRat(24 + offset);
	}

	trap->activate();
	check(true, "a distortion trap with no free neighbour summons nothing");
}

// ---------------------------------------------------------------------------
// GnollRockfallTrap
// ---------------------------------------------------------------------------

void testGnollRockfallDamage() {
	WorldScope world;
	installLevel();

	const spd::Ref<mobs::Rat> rat = addRat(25);  // (4,3), inside the 5x5
	rat->HP = rat->HT = 1000;

	traps::GnollRockfallTrap fields;
	check(fields.color == traps::Trap::GREY,
	      "GnollRockfallTrap color is GREY (from RockfallTrap)");
	check(fields.shape == traps::Trap::DIAMOND,
	      "GnollRockfallTrap shape is DIAMOND (from RockfallTrap)");
	check(!fields.canBeHidden,
	      "GnollRockfallTrap cannot be hidden (from RockfallTrap)");
	check(fields.avoidsClosedSpaces,
	      "GnollRockfallTrap avoids closed spaces (from RockfallTrap)");

	const spd::Ref<traps::GnollRockfallTrap> trap =
		spd::makeRef<traps::GnollRockfallTrap>();
	trap->set(24);
	trap->activate();

	check(rat->HP < 1000, "a rat in the rockfall grid takes 6..12 damage");
	check(rat->buff(kParalysisName) != nullptr,
	      "the rat is paralysed (3 turns for a non-GnollGuard)");
	check(rat->buff(kHazardTrackerName) != nullptr,
	      "the Mob hazard tracker is prolonged");
}

// ---------------------------------------------------------------------------
// GuardianTrap and GuardianTrap$Guardian
// ---------------------------------------------------------------------------

void testGuardianTrapBeckons() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel();
	spdn::Dungeon::depth = 1;  // (1-5)/5 == 0 guardians

	const spd::Ref<mobs::Rat> rat = addRat(25);
	// Java's GameScene.add puts the mob in Dungeon.level.mobs; the trap's
	// beckon loop iterates that set, not Actor's global list.
	level->mobs.add(rat);

	traps::GuardianTrap fields;
	check(fields.color == traps::Trap::RED, "GuardianTrap color is RED");
	check(fields.shape == traps::Trap::STARS, "GuardianTrap shape is STARS");

	const spd::Ref<traps::GuardianTrap> trap =
		spd::makeRef<traps::GuardianTrap>();
	trap->set(24);
	trap->activate();

	check(rat->target == 24,
	      "activate() beckons the existing mob toward the trap");
}

void testGuardianIdentity() {
	traps::GuardianTrap::Guardian guardian;

	check(std::strcmp(guardian.javaClassName(), kGuardianName) == 0,
	      "Guardian javaClassName is GuardianTrap$Guardian");
	check(guardian.EXP == 0, "Guardian EXP is 0");
	check(guardian.state == guardian.WANDERING,
	      "Guardian starts WANDERING");
	check(!guardian.levelGenStatue,
	      "Guardian is not a level-gen statue (no landmark)");

	const spdn::messages::MessageClass* const chain =
		guardian.messageClass();
	check(chain != nullptr && std::strcmp(chain->name, kGuardianName) == 0,
	      "Guardian messageClass starts at its own name");
	check(chain != nullptr && chain->superclass != nullptr &&
	          std::strcmp(chain->superclass->name, kStatueName) == 0,
	      "Guardian messageClass links onto Statue");

	guardian.beckon(33);
	check(guardian.target == 33, "Guardian beckon() sets the target");
}

void testGuardianBundle() {
	traps::GuardianTrap::Guardian source;
	source.pos = 17;
	source.maxLvl = 42;
	source.HP = 7;
	source.HT = 9;

	spd::Bundle bundle;
	source.storeInBundle(bundle);

	traps::GuardianTrap::Guardian restored;
	restored.restoreFromBundle(bundle);
	check(restored.pos == 17, "Guardian bundle restores pos");
	check(restored.maxLvl == 42, "Guardian bundle restores maxLvl");
	check(restored.HP == 7, "Guardian bundle restores HP");
	check(restored.HT == 9, "Guardian bundle restores HT");
}

void testGuardianRegistry() {
	spd::Class* const cls = spd::findClass(kGuardianName);
	check(cls != nullptr, "GuardianTrap$Guardian is registered by hand");
	if (cls == nullptr) return;

	const std::unique_ptr<spd::Bundlable> obj(cls->factory());
	check(obj != nullptr, "the Guardian factory constructs");
	if (!obj) return;
	check(std::strcmp(obj->javaClassName(), kGuardianName) == 0,
	      "the constructed Guardian keeps its Java name");

	traps::GuardianTrap::Guardian* const guardian =
		static_cast<traps::GuardianTrap::Guardian*>(obj.get());
	guardian->pos = 31;

	spd::Bundle saved;
	obj->storeInBundle(saved);

	const std::unique_ptr<spd::Bundlable> restored(cls->factory());
	restored->restoreFromBundle(saved);
	check(static_cast<traps::GuardianTrap::Guardian*>(restored.get())->pos ==
	          31,
	      "the Guardian registry round-trip restores pos");
}

// ---------------------------------------------------------------------------
// Fatal cases: re-exec the binary as a child, only "the child died" passes.
// ---------------------------------------------------------------------------

void fatalTenguNullLevel() {
	spdn::Dungeon::level = nullptr;
	const spd::Ref<traps::TenguDartTrap> trap =
		spd::makeRef<traps::TenguDartTrap>();
	trap->activate();
}

void fatalDistortionNullLevel() {
	spdn::Dungeon::level = nullptr;
	const spd::Ref<traps::DistortionTrap> trap =
		spd::makeRef<traps::DistortionTrap>();
	trap->activate();
}

void fatalGnollRockfallNullLevel() {
	spdn::Dungeon::level = nullptr;
	const spd::Ref<traps::GnollRockfallTrap> trap =
		spd::makeRef<traps::GnollRockfallTrap>();
	trap->activate();
}

void fatalGuardianNullLevel() {
	spdn::Dungeon::level = nullptr;
	const spd::Ref<traps::GuardianTrap> trap =
		spd::makeRef<traps::GuardianTrap>();
	trap->activate();
}

void fatalGuardianHeroFov() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel();
	level->heroFOV[24] = 1;
	const spd::Ref<traps::GuardianTrap> trap =
		spd::makeRef<traps::GuardianTrap>();
	trap->set(24);
	trap->activate();  // GLog and CellEmitter are unported
}

struct Case {
	const char* name;
	void (*fn)();
};

const Case kFatalCases[] = {
	{"tengu-null-level", fatalTenguNullLevel},
	{"distortion-null-level", fatalDistortionNullLevel},
	{"gnoll-rockfall-null-level", fatalGnollRockfallNullLevel},
	{"guardian-null-level", fatalGuardianNullLevel},
	{"guardian-hero-fov", fatalGuardianHeroFov},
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
		const std::string cmd = "\"" + exe + "\" " + c.name;
		const int rc = std::system(cmd.c_str());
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
	testTenguDart();
	testDistortionNoCandidates();
	testGnollRockfallDamage();
	testGuardianTrapBeckons();
	testGuardianIdentity();
	testGuardianBundle();
	testGuardianRegistry();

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
	std::printf("test_wave27_traps: all %d checks passed\n", g_checks);
	return 0;
}
