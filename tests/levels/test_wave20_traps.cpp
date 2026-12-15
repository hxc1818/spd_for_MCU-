// Headless test for the wave-20 traps:
//   levels/traps/WornDartTrap, PoisonDartTrap, ToxicTrap, BurningTrap.
//
// WHAT THIS PINS
//   * each trap's instance-initializer data: color/shape, and the dart traps'
//     canBeHidden=false / avoidsClosedSpaces=true;
//   * class identity: javaClassName(), isInstanceOf() (own name, Trap, and
//     not a Mob) and the messageClass() chain linked onto Trap's;
//   * the Messages text: name() and desc() resolve for every trap;
//   * registry construction for all four names (each .cpp registers itself,
//     so the generated registry has no stub for them);
//   * WornDartTrap::activate():
//       - a char on the trap cell is hit and gets the Mob hazard tracker;
//       - an empty cell with a nearby char selects the NEAREST reachable char
//         (only that one is damaged);
//       - a char beyond the view-distance cap is not targeted;
//       - a wall between the trap and the char makes the PROJECTILE
//         Ballistica collide short, so the char is not targeted;
//       - the heroFOV branch applies the same damage (its missile pause is
//         the documented VFX-only redesign);
//   * PoisonDartTrap::activate(): the dart damage AND Poison.set(), the
//     canTarget() gate, and poisonAmount() = 9 + round(2*depth/3);
//   * ToxicTrap::activate(): a ToxicGas blob seeded with 300 + 20*depth,
//     scheduled through Actor.add, plus the hazard tracker on a Mob
//     neighbour and NOT on the Hero neighbour;
//   * BurningTrap::activate(): Fire seeded with 2 on every non-solid
//     NEIGHBOURS9 cell (volume 8*2 here), the solid gate, and the hazard
//     tracker on a Mob on a non-solid neighbour only.
//
// FATAL PATHS (run as re-executed subprocesses, because spd::throwJavaException
// aborts and this build is -fno-exceptions):
//   * each trap's activate() with Dungeon.level == null (Java's NPE);
//   * BurningTrap at pos 0 on a 5x5 level: solid[pos - width - 1] is Java's
//     ArrayIndexOutOfBoundsException.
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

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Rat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/BurningTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/PoisonDartTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/ToxicTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/Trap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/WornDartTrap.h"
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
namespace traps = levels::traps;
namespace actors = spdn::actors;
namespace mobs = actors::mobs;
namespace buffs = actors::buffs;
namespace blobs = actors::blobs;

const char* const kTrapName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.Trap";
const char* const kWornDartName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.WornDartTrap";
const char* const kPoisonDartName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.PoisonDartTrap";
const char* const kToxicName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.ToxicTrap";
const char* const kBurningName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.BurningTrap";
const char* const kMobName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Mob";

const char* const kHazard =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.Trap$"
	"HazardAssistTracker";
const char* const kPoison =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Poison";
const char* const kToxicGas =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.ToxicGas";
const char* const kFire =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Fire";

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
		       "TestWave20TrapsLevel";
	}

	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
};

// Exposes the protected poisonAmount()/canTarget() seams the way a Java test
// in the same package could.
class ProbePoisonDartTrap : public traps::PoisonDartTrap {
public:
	int exposePoisonAmount() { return poisonAmount(); }
};

class NoTargetPoisonDartTrap : public traps::PoisonDartTrap {
public:
	bool canTarget(actors::Char& ch) override {
		(void)ch;
		return false;
	}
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
// passable/solid arrays Ballistica and the trap solid gates read (the map
// borders become solid, as in Java).
spd::Ref<TestLevel> installLevel(int w = 5, int h = 5) {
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

void checkRegistered(const char* javaName) {
	spd::Class* const cls = spd::findClass(javaName);
	check(cls != nullptr, "the trap class is registered by hand");
	if (cls != nullptr) {
		const std::unique_ptr<spd::Bundlable> obj(cls->factory());
		check(obj != nullptr, "the registered factory constructs");
		check(obj != nullptr &&
		          std::strcmp(obj->javaClassName(), javaName) == 0,
		      "the constructed object keeps its Java name");
	}
}

void testIdentityAndRegistry() {
	checkTrapIdentity<traps::WornDartTrap>(kWornDartName, "worn dart trap");
	checkTrapIdentity<traps::PoisonDartTrap>(kPoisonDartName,
	                                         "poison dart trap");
	checkTrapIdentity<traps::ToxicTrap>(kToxicName, "toxic gas trap");
	checkTrapIdentity<traps::BurningTrap>(kBurningName, "burning trap");

	checkRegistered(kWornDartName);
	checkRegistered(kPoisonDartName);
	checkRegistered(kToxicName);
	checkRegistered(kBurningName);
}

void testWornDartTrapFields() {
	traps::WornDartTrap trap;
	check(trap.color == traps::Trap::GREY, "WornDartTrap color is GREY");
	check(trap.shape == traps::Trap::CROSSHAIR,
	      "WornDartTrap shape is CROSSHAIR");
	check(!trap.canBeHidden, "WornDartTrap cannot be hidden");
	check(trap.avoidsClosedSpaces, "WornDartTrap avoids closed spaces");
	check(trap.disarmedByActivation,
	      "WornDartTrap disarms on activation (base default)");
}

void testWornDartDirectHit() {
	WorldScope world;
	installLevel();

	const spd::Ref<traps::WornDartTrap> trap =
		spd::makeRef<traps::WornDartTrap>();
	trap->set(12);

	const spd::Ref<mobs::Rat> rat = addRat(12);

	trap->activate();

	check(rat->HP < 100, "WornDartTrap damages the char on its cell");
	check(rat->HP >= 100 - 8, "the dart damage stays in its Java range");
	check(rat->buff(kHazard) != nullptr,
	      "WornDartTrap gives a Mob the hazard tracker");
}

void testWornDartFovBranch() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel();

	const spd::Ref<traps::WornDartTrap> trap =
		spd::makeRef<traps::WornDartTrap>();
	trap->set(12);
	level->heroFOV[12] = 1;

	const spd::Ref<mobs::Rat> rat = addRat(12);

	trap->activate();

	check(rat->HP < 100,
	      "the heroFOV branch applies the callback damage");
	check(rat->buff(kHazard) != nullptr,
	      "the heroFOV branch keeps the hazard tracker");
}

void testWornDartNearestTarget() {
	WorldScope world;
	installLevel();

	const spd::Ref<traps::WornDartTrap> trap =
		spd::makeRef<traps::WornDartTrap>();
	trap->set(12);

	// Two chars: (1,1) is sqrt(2) away, (3,2) is 1 away. The nearer one
	// must be selected.
	const spd::Ref<mobs::Rat> farRat = addRat(6);
	const spd::Ref<mobs::Rat> nearRat = addRat(13);

	trap->activate();

	check(nearRat->HP < 100, "WornDartTrap hits the nearest char");
	check(farRat->HP == 100, "the farther char is not hit");
}

void testWornDartRangeGate() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel(10, 10);
	level->viewDistance = 2;  // range = max(6, 2) + 0.5 = 6.5

	const spd::Ref<traps::WornDartTrap> trap =
		spd::makeRef<traps::WornDartTrap>();
	trap->set(12);

	// (8,8) is ~9.2 away from (2,1): beyond the cap.
	const spd::Ref<mobs::Rat> farTarget = addRat(88);
	trap->activate();
	check(farTarget->HP == 100,
	      "a char beyond the view-distance cap is not targeted");

	// (3,1) is 1 away: inside the cap.
	const spd::Ref<mobs::Rat> nearTarget = addRat(13);
	trap->activate();
	check(nearTarget->HP < 100, "a char inside the cap is targeted");
}

void testWornDartWallBlocks() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel();

	const spd::Ref<traps::WornDartTrap> trap =
		spd::makeRef<traps::WornDartTrap>();
	trap->set(12);

	const spd::Ref<mobs::Rat> rat = addRat(10);

	// A wall directly between the trap (12) and the char (10).
	level->map[11] = levels::Terrain::WALL;
	level->buildFlagMaps();

	trap->activate();

	check(rat->HP == 100,
	      "a wall makes the projectile Ballistica collide short");
}

void testPoisonDartTrapFields() {
	traps::PoisonDartTrap trap;
	check(trap.color == traps::Trap::GREEN,
	      "PoisonDartTrap color is GREEN");
	check(trap.shape == traps::Trap::CROSSHAIR,
	      "PoisonDartTrap shape is CROSSHAIR");
	check(!trap.canBeHidden, "PoisonDartTrap cannot be hidden");
	check(trap.avoidsClosedSpaces, "PoisonDartTrap avoids closed spaces");
}

void testPoisonDartHit() {
	WorldScope world;
	installLevel();

	const spd::Ref<traps::PoisonDartTrap> trap =
		spd::makeRef<traps::PoisonDartTrap>();
	trap->set(12);

	const spd::Ref<mobs::Rat> rat = addRat(12);

	trap->activate();

	check(rat->HP < 100, "PoisonDartTrap damages the char on its cell");
	check(rat->buff(kPoison) != nullptr,
	      "PoisonDartTrap applies Poison");
	check(rat->buff(kHazard) != nullptr,
	      "PoisonDartTrap gives a Mob the hazard tracker");
}

void testPoisonDartCanTargetGate() {
	WorldScope world;
	installLevel();

	const spd::Ref<NoTargetPoisonDartTrap> trap =
		spd::makeRef<NoTargetPoisonDartTrap>();
	trap->set(12);

	const spd::Ref<mobs::Rat> rat = addRat(12);

	trap->activate();

	check(rat->HP == 100, "canTarget()=false blocks the dart");
	check(rat->buff(kPoison) == nullptr,
	      "canTarget()=false blocks the poison");
}

void testPoisonDartPoisonAmount() {
	WorldScope world;
	installLevel();

	const spd::Ref<ProbePoisonDartTrap> trap =
		spd::makeRef<ProbePoisonDartTrap>();
	trap->set(12);

	spdn::Dungeon::depth = 1;
	check(trap->exposePoisonAmount() == 10,
	      "poisonAmount at depth 1 is 9 + round(2/3) = 10");

	spdn::Dungeon::depth = 5;
	check(trap->exposePoisonAmount() == 12,
	      "poisonAmount at depth 5 is 9 + round(10/3) = 12");
}

void testToxicTrap() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel();

	const spd::Ref<traps::ToxicTrap> trap = spd::makeRef<traps::ToxicTrap>();
	trap->set(12);

	check(trap->color == traps::Trap::GREEN, "ToxicTrap color is GREEN");
	check(trap->shape == traps::Trap::GRILL, "ToxicTrap shape is GRILL");

	const spd::Ref<mobs::Rat> rat = addRat(13);
	const spd::Ref<actors::hero::Hero> hero =
		spd::makeRef<actors::hero::Hero>();
	hero->pos = 11;
	actors::Actor::add(hero);

	spdn::Dungeon::depth = 1;
	trap->activate();

	spd::Class* const toxicGasClass = spd::findClass(kToxicGas);
	check(toxicGasClass != nullptr, "ToxicGas is registered");
	if (toxicGasClass != nullptr) {
		const spd::Ref<blobs::Blob> gas = level->blobs.get(toxicGasClass);
		check(gas != nullptr, "ToxicTrap seeds a ToxicGas blob");
		if (gas != nullptr) {
			check(gas->cur[12] == 300 + 20 * 1,
			      "the gas amount is 300 + 20 * scalingDepth");
			check(gas->volume == 320, "the blob volume matches");
		}
	}

	check(rat->buff(kHazard) != nullptr,
	      "ToxicTrap gives a Mob neighbour the hazard tracker");
	check(hero->buff(kHazard) == nullptr,
	      "ToxicTrap does not treat the Hero as a Mob");
}

void testBurningTrap() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel();

	const spd::Ref<traps::BurningTrap> trap =
		spd::makeRef<traps::BurningTrap>();
	trap->set(12);

	check(trap->color == traps::Trap::ORANGE,
	      "BurningTrap color is ORANGE");
	check(trap->shape == traps::Trap::DOTS, "BurningTrap shape is DOTS");

	// Make cell 11 solid: the trap must skip it entirely.
	level->map[11] = levels::Terrain::WALL;
	level->buildFlagMaps();
	check(level->solid[11] != 0, "cell 11 is solid");

	const spd::Ref<mobs::Rat> openRat = addRat(13);
	const spd::Ref<mobs::Rat> walledRat = addRat(11);

	trap->activate();

	spd::Class* const fireClass = spd::findClass(kFire);
	check(fireClass != nullptr, "Fire is registered");
	if (fireClass != nullptr) {
		const spd::Ref<blobs::Blob> fire = level->blobs.get(fireClass);
		check(fire != nullptr, "BurningTrap seeds a Fire blob");
		if (fire != nullptr) {
			check(fire->cur[12] == 2, "the trap cell is ignited");
			check(fire->cur[13] == 2,
			      "a non-solid neighbour is ignited");
			check(fire->cur[11] == 0,
			      "a solid neighbour is not ignited");
			check(fire->volume == 8 * 2,
			      "eight non-solid neighbours each got 2");
		}
	}

	check(openRat->buff(kHazard) != nullptr,
	      "BurningTrap gives a Mob on a non-solid cell the tracker");
	check(walledRat->buff(kHazard) == nullptr,
	      "BurningTrap skips the tracker on a solid cell");
}

// ---------------------------------------------------------------------------
// Fatal cases: re-exec the binary as a child, only "the child died" passes.
// ---------------------------------------------------------------------------

void fatalWornDartNullLevel() {
	spdn::Dungeon::level = nullptr;
	const spd::Ref<traps::WornDartTrap> trap =
		spd::makeRef<traps::WornDartTrap>();
	trap->activate();
}

void fatalPoisonDartNullLevel() {
	spdn::Dungeon::level = nullptr;
	const spd::Ref<traps::PoisonDartTrap> trap =
		spd::makeRef<traps::PoisonDartTrap>();
	trap->activate();
}

void fatalToxicNullLevel() {
	spdn::Dungeon::level = nullptr;
	const spd::Ref<traps::ToxicTrap> trap =
		spd::makeRef<traps::ToxicTrap>();
	trap->activate();
}

void fatalBurningNullLevel() {
	spdn::Dungeon::level = nullptr;
	const spd::Ref<traps::BurningTrap> trap =
		spd::makeRef<traps::BurningTrap>();
	trap->activate();
}

void fatalBurningSolidOutOfRange() {
	const spd::Ref<TestLevel> level = spd::makeRef<TestLevel>();
	level->setSize(5, 5);
	for (int32_t& tile : level->map) {
		tile = levels::Terrain::EMPTY;
	}
	level->buildFlagMaps();
	spdn::Dungeon::level = level;

	const spd::Ref<traps::BurningTrap> trap =
		spd::makeRef<traps::BurningTrap>();
	trap->set(0);  // pos + (-width - 1) is negative
	trap->activate();
}

struct Case {
	const char* name;
	void (*fn)();
};

const Case kFatalCases[] = {
	{"worndart-null-level", fatalWornDartNullLevel},
	{"poisondart-null-level", fatalPoisonDartNullLevel},
	{"toxictrap-null-level", fatalToxicNullLevel},
	{"burningtrap-null-level", fatalBurningNullLevel},
	{"burningtrap-solid-oob", fatalBurningSolidOutOfRange},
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
		std::printf("  %-24s -> child exit %d (%s)\n", c.name, rc,
		            died ? "aborted as expected" : "DID NOT ABORT");
		if (!died) ++failures;
	}
	return failures;
}

}  // namespace

int main(int argc, char** argv) {
	if (argc > 1) return runChild(argv[1]);

	testIdentityAndRegistry();
	testWornDartTrapFields();
	testWornDartDirectHit();
	testWornDartFovBranch();
	testWornDartNearestTarget();
	testWornDartRangeGate();
	testWornDartWallBlocks();
	testPoisonDartTrapFields();
	testPoisonDartHit();
	testPoisonDartCanTargetGate();
	testPoisonDartPoisonAmount();
	testToxicTrap();
	testBurningTrap();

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
	std::printf("test_wave20_traps: all %d checks passed\n", g_checks);
	return 0;
}
