// Headless test for the wave-21 traps:
//   levels/traps/FlashingTrap, DisintegrationTrap, WeakeningTrap, BlazingTrap.
//
// WHAT THIS PINS
//   * each trap's instance-initializer data: color/shape, and the
//     disarmedByActivation/avoidsClosedSpaces/canBeHidden flags the Java
//     initializers set;
//   * class identity: javaClassName(), isInstanceOf() (own name, Trap, and
//     not a Mob) and the messageClass() chain linked onto Trap's;
//   * the Messages text: name() and desc() resolve for every trap;
//   * registry construction for all four names (each .cpp registers itself,
//     so the generated registry has no stub for them);
//   * FlashingTrap::activate():
//       - a Mob on the trap cell gets Bleeding, Blindness and Cripple, the
//         hazard tracker, HUNTING is reset to WANDERING and beckon() sets a
//         wander target;
//       - an empty trap cell leaves a neighbouring char untouched;
//       - the Hero gets the buffs but NOT the Mob-only hazard tracker;
//   * DisintegrationTrap::activate():
//       - a char on the trap cell takes NormalIntRange(30, 50)+depth damage
//         and the Mob hazard tracker;
//       - an empty cell selects the NEAREST reachable char (only that one is
//         damaged);
//       - a char beyond the view-distance cap is not targeted;
//       - a wall between the trap and the char makes the PROJECTILE
//         Ballistica collide short, so the char is not targeted;
//       - the heap on the trap cell is exploded (destroyed when empty);
//   * WeakeningTrap::activate(): Weakness on a plain Mob (plus the hazard
//     tracker) and on a BOSS-property Mob;
//   * BlazingTrap::activate(): Fire seeded with 5 on normal reachable cells
//     and 1 on pit/water cells (volume 7*5+2 here -- the solid border is
//     unreachable), the blob scheduled through Actor.add, and the hazard
//     tracker on a Mob standing on a reachable cell.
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

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Rat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/BlazingTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/DisintegrationTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/FlashingTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/Trap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/WeakeningTrap.h"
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
namespace blobs = actors::blobs;

const char* const kTrapName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.Trap";
const char* const kFlashingName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.FlashingTrap";
const char* const kDisintegrationName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.DisintegrationTrap";
const char* const kWeakeningName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.WeakeningTrap";
const char* const kBlazingName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.BlazingTrap";
const char* const kMobName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Mob";

const char* const kHazard =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.Trap$"
	"HazardAssistTracker";
const char* const kBleeding =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Bleeding";
const char* const kBlindness =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Blindness";
const char* const kCripple =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Cripple";
const char* const kWeakness =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Weakness";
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
		       "TestWave21TrapsLevel";
	}

	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
};

// A Rat that carries the BOSS property, so WeakeningTrap's BOSS/MINIBOSS
// branch is exercised. properties_ is Char's protected set; a subclass may
// fill it exactly like the mob constructors do.
class BossRat : public mobs::Rat {
public:
	BossRat() { properties_.add(actors::Char::Property::BOSS); }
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
// passable/solid arrays Ballistica, PathFinder and the trap solid gates read
// (the map borders become solid, as in Java).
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

spd::Ref<BossRat> addBossRat(int pos, int hp = 100) {
	const spd::Ref<BossRat> rat = spd::makeRef<BossRat>();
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
	checkTrapIdentity<traps::FlashingTrap>(kFlashingName, "flashing trap");
	checkTrapIdentity<traps::DisintegrationTrap>(kDisintegrationName,
	                                             "disintegration trap");
	checkTrapIdentity<traps::WeakeningTrap>(kWeakeningName, "weakening trap");
	checkTrapIdentity<traps::BlazingTrap>(kBlazingName, "blazing trap");

	checkRegistered(kFlashingName);
	checkRegistered(kDisintegrationName);
	checkRegistered(kWeakeningName);
	checkRegistered(kBlazingName);
}

void testFlashingTrapFields() {
	traps::FlashingTrap trap;
	check(trap.color == traps::Trap::GREY, "FlashingTrap color is GREY");
	check(trap.shape == traps::Trap::STARS, "FlashingTrap shape is STARS");
	check(!trap.disarmedByActivation,
	      "FlashingTrap is not disarmed by activation");
	check(trap.avoidsClosedSpaces, "FlashingTrap avoids closed spaces");
	check(trap.canBeHidden, "FlashingTrap keeps the base canBeHidden");
}

void testFlashingTrapOnMob() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel();

	const spd::Ref<traps::FlashingTrap> trap =
		spd::makeRef<traps::FlashingTrap>();
	trap->set(12);

	const spd::Ref<mobs::Rat> rat = addRat(12);
	rat->state = rat->HUNTING;

	trap->activate();

	check(rat->buff(kBleeding) != nullptr, "FlashingTrap applies Bleeding");
	check(rat->buff(kBlindness) != nullptr,
	      "FlashingTrap applies Blindness");
	check(rat->buff(kCripple) != nullptr, "FlashingTrap applies Cripple");
	check(rat->buff(kHazard) != nullptr,
	      "FlashingTrap gives a Mob the hazard tracker");
	check(rat->state == rat->WANDERING,
	      "FlashingTrap resets HUNTING to WANDERING");
	check(rat->target >= 0 && rat->target < level->length(),
	      "beckon() set an in-bounds wander target");
}

void testFlashingTrapEmptyCell() {
	WorldScope world;
	installLevel();

	const spd::Ref<traps::FlashingTrap> trap =
		spd::makeRef<traps::FlashingTrap>();
	trap->set(12);

	const spd::Ref<mobs::Rat> rat = addRat(13);

	trap->activate();

	check(rat->buff(kBleeding) == nullptr,
	      "an empty trap cell applies no Bleeding to the neighbour");
	check(rat->buff(kBlindness) == nullptr,
	      "an empty trap cell applies no Blindness to the neighbour");
	check(rat->buff(kCripple) == nullptr,
	      "an empty trap cell applies no Cripple to the neighbour");
	check(rat->buff(kHazard) == nullptr,
	      "an empty trap cell applies no hazard tracker to the neighbour");
}

void testFlashingTrapHeroIsNotMob() {
	WorldScope world;
	installLevel();

	const spd::Ref<traps::FlashingTrap> trap =
		spd::makeRef<traps::FlashingTrap>();
	trap->set(12);

	const spd::Ref<actors::hero::Hero> hero =
		spd::makeRef<actors::hero::Hero>();
	hero->pos = 12;
	actors::Actor::add(hero);

	trap->activate();

	check(hero->buff(kBlindness) != nullptr,
	      "FlashingTrap applies Blindness to the Hero");
	check(hero->buff(kCripple) != nullptr,
	      "FlashingTrap applies Cripple to the Hero");
	check(hero->buff(kHazard) == nullptr,
	      "FlashingTrap does not treat the Hero as a Mob");
}

void testDisintegrationTrapFields() {
	traps::DisintegrationTrap trap;
	check(trap.color == traps::Trap::VIOLET,
	      "DisintegrationTrap color is VIOLET");
	check(trap.shape == traps::Trap::CROSSHAIR,
	      "DisintegrationTrap shape is CROSSHAIR");
	check(!trap.canBeHidden, "DisintegrationTrap cannot be hidden");
	check(trap.avoidsClosedSpaces,
	      "DisintegrationTrap avoids closed spaces");
}

void testDisintegrationDirectHit() {
	WorldScope world;
	installLevel();

	const spd::Ref<traps::DisintegrationTrap> trap =
		spd::makeRef<traps::DisintegrationTrap>();
	trap->set(12);

	const spd::Ref<mobs::Rat> rat = addRat(12);

	trap->activate();

	check(rat->HP < 100,
	      "DisintegrationTrap damages the char on its cell");
	check(rat->HP >= 100 - (50 + 1),
	      "the damage is at most NormalIntRange max + scalingDepth");
	check(rat->buff(kHazard) != nullptr,
	      "DisintegrationTrap gives a Mob the hazard tracker");
}

void testDisintegrationNearestTarget() {
	WorldScope world;
	installLevel();

	const spd::Ref<traps::DisintegrationTrap> trap =
		spd::makeRef<traps::DisintegrationTrap>();
	trap->set(12);

	// (1,1) is sqrt(2) from the trap (2,2); (3,2) is 1 away.
	const spd::Ref<mobs::Rat> fartherRat = addRat(6);
	const spd::Ref<mobs::Rat> closerRat = addRat(13);

	trap->activate();

	check(closerRat->HP < 100, "DisintegrationTrap hits the nearest char");
	check(fartherRat->HP == 100, "the farther char is not hit");
}

void testDisintegrationRangeGate() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel(10, 10);
	level->viewDistance = 2;  // range = max(6, 2) + 0.5 = 6.5

	const spd::Ref<traps::DisintegrationTrap> trap =
		spd::makeRef<traps::DisintegrationTrap>();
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
	check(farTarget->HP == 100, "the far char stays untargeted");
}

void testDisintegrationWallBlocks() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel(7, 7);

	const spd::Ref<traps::DisintegrationTrap> trap =
		spd::makeRef<traps::DisintegrationTrap>();
	trap->set(24);  // (3,3)

	const spd::Ref<mobs::Rat> rat = addRat(26);  // (5,3), interior

	// A wall directly between the trap (24) and the char (26).
	level->map[25] = levels::Terrain::WALL;
	level->buildFlagMaps();

	trap->activate();

	check(rat->HP == 100,
	      "a wall makes the projectile Ballistica collide short");
}

void testDisintegrationHeapExplodes() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel();

	const spd::Ref<traps::DisintegrationTrap> trap =
		spd::makeRef<traps::DisintegrationTrap>();
	trap->set(12);

	const spd::Ref<spdn::items::Heap> heap = spd::makeRef<spdn::items::Heap>();
	heap->pos = 12;
	level->heaps.put(12, heap);

	trap->activate();

	check(level->heaps.get(12) == nullptr,
	      "the empty heap on the trap cell is exploded and destroyed");
}

void testWeakeningTrap() {
	WorldScope world;
	installLevel();

	traps::WeakeningTrap fields;
	check(fields.color == traps::Trap::GREEN,
	      "WeakeningTrap color is GREEN");
	check(fields.shape == traps::Trap::WAVES,
	      "WeakeningTrap shape is WAVES");

	const spd::Ref<traps::WeakeningTrap> trap =
		spd::makeRef<traps::WeakeningTrap>();
	trap->set(12);

	const spd::Ref<mobs::Rat> rat = addRat(12);
	trap->activate();

	check(rat->buff(kWeakness) != nullptr, "WeakeningTrap applies Weakness");
	check(rat->buff(kHazard) != nullptr,
	      "WeakeningTrap gives a Mob the hazard tracker");
}

void testWeakeningTrapBoss() {
	WorldScope world;
	installLevel();

	const spd::Ref<traps::WeakeningTrap> trap =
		spd::makeRef<traps::WeakeningTrap>();
	trap->set(12);

	const spd::Ref<BossRat> boss = addBossRat(12);
	trap->activate();

	check(boss->buff(kWeakness) != nullptr,
	      "the BOSS half-duration prolong runs and Weakness is attached");
	check(boss->buff(kHazard) != nullptr,
	      "a boss Mob still gets the hazard tracker");
}

void testBlazingTrap() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel();

	const spd::Ref<traps::BlazingTrap> trap =
		spd::makeRef<traps::BlazingTrap>();
	trap->set(12);

	check(trap->color == traps::Trap::ORANGE,
	      "BlazingTrap color is ORANGE");
	check(trap->shape == traps::Trap::STARS,
	      "BlazingTrap shape is STARS");

	// Pit and water cells take 1 instead of 5.
	level->pit[7] = 1;
	level->water[11] = 1;

	const spd::Ref<mobs::Rat> rat = addRat(13);

	trap->activate();

	spd::Class* const fireClass = spd::findClass(kFire);
	check(fireClass != nullptr, "Fire is registered");
	if (fireClass != nullptr) {
		const spd::Ref<blobs::Blob> fire = level->blobs.get(fireClass);
		check(fire != nullptr, "BlazingTrap seeds a Fire blob");
		if (fire != nullptr) {
			check(fire->cur[12] == 5,
			      "the trap cell is ignited with 5");
			check(fire->cur[13] == 5,
			      "a normal neighbour is ignited with 5");
			check(fire->cur[7] == 1, "a pit cell is ignited with 1");
			check(fire->cur[11] == 1, "a water cell is ignited with 1");
			check(fire->cur[0] == 0,
			      "the solid border is unreachable and not ignited");
			check(fire->volume == 7 * 5 + 2,
			      "seven normal cells at 5 plus pit/water at 1");
		}
	}

	check(rat->buff(kHazard) != nullptr,
	      "BlazingTrap gives a Mob on a reachable cell the tracker");
}

// ---------------------------------------------------------------------------
// Fatal cases: re-exec the binary as a child, only "the child died" passes.
// ---------------------------------------------------------------------------

void fatalFlashingNullLevel() {
	spdn::Dungeon::level = nullptr;
	const spd::Ref<traps::FlashingTrap> trap =
		spd::makeRef<traps::FlashingTrap>();
	trap->activate();
}

void fatalDisintegrationNullLevel() {
	spdn::Dungeon::level = nullptr;
	const spd::Ref<traps::DisintegrationTrap> trap =
		spd::makeRef<traps::DisintegrationTrap>();
	trap->activate();
}

void fatalWeakeningNullLevel() {
	spdn::Dungeon::level = nullptr;
	const spd::Ref<traps::WeakeningTrap> trap =
		spd::makeRef<traps::WeakeningTrap>();
	trap->activate();
}

void fatalBlazingNullLevel() {
	spdn::Dungeon::level = nullptr;
	const spd::Ref<traps::BlazingTrap> trap =
		spd::makeRef<traps::BlazingTrap>();
	trap->activate();
}

struct Case {
	const char* name;
	void (*fn)();
};

const Case kFatalCases[] = {
	{"flashing-null-level", fatalFlashingNullLevel},
	{"disintegration-null-level", fatalDisintegrationNullLevel},
	{"weakening-null-level", fatalWeakeningNullLevel},
	{"blazing-null-level", fatalBlazingNullLevel},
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
	testFlashingTrapFields();
	testFlashingTrapOnMob();
	testFlashingTrapEmptyCell();
	testFlashingTrapHeroIsNotMob();
	testDisintegrationTrapFields();
	testDisintegrationDirectHit();
	testDisintegrationNearestTarget();
	testDisintegrationRangeGate();
	testDisintegrationWallBlocks();
	testDisintegrationHeapExplodes();
	testWeakeningTrap();
	testWeakeningTrapBoss();
	testBlazingTrap();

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
	std::printf("test_wave21_traps: all %d checks passed\n", g_checks);
	return 0;
}
