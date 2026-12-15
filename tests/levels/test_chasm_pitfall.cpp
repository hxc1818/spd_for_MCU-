// Headless test for the wave-25A port of Chasm and PitfallTrap.
//
// WHAT THIS PINS
//   * Chasm::mobFall(): a dead mob touches nothing (no hazard tracker, no
//     die()); a live mob gets Trap.HazardAssistTracker prolonged and then
//     dies.
//   * Chasm::heroLand(): on a plain floor the hero is occupied, Cripple is
//     prolonged, Bleeding is affected with Chasm as its source, and the fall
//     damage is max(HP/2, NormalIntRange(HP/2, HT/4)).
//   * Chasm::Falling: actPriority() is VFX_PRIO, act() lands the hero and
//     detaches.
//   * PitfallTrap::activate(): the DelayedPit buff is appended to the hero
//     with the current depth/branch and the nine open neighbouring cells.
//   * DelayedPit::act(): drops every item of a plain heap into
//     Dungeon.droppedItems(depth+1) and removes the heap; a FOR_SALE heap is
//     left alone; returns true and detaches when the hero does not fall.
//   * DelayedPit save round-trip: positions/depth/branch/ignore_allies.
//   * registry construction for PitfallTrap, DelayedPit and Falling.
//
// Every map is 7x7 and every actor sits on an interior cell.
//
// FATAL PATHS (re-executed subprocesses, because throwJavaException aborts and
// this build is -fno-exceptions):
//   * Chasm::heroFall() with a live hero (InterlevelScene is unported);
//   * DelayedPit::act() with the hero standing on one of its positions
//     (Chasm.heroFall is the above).
// A child that walks into a fatal case and survives returns 42, so "the fatal
// call is missing" differs from "the child crashed". The parent accepts any
// nonzero code except -1 and the two sentinels (Windows aborts can be negative
// NTSTATUS values).
//
// No gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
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
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Bleeding.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Cripple.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Rat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/Chasm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/PitfallTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/Trap.h"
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
namespace features = levels::features;
namespace actors = spdn::actors;
namespace buffs = actors::buffs;
namespace mobs = actors::mobs;
namespace items = spdn::items;
namespace wutils = spd::game::com::watabou::utils;

const char* const kPitfallName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.PitfallTrap";
const char* const kDelayedPitName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.PitfallTrap$"
	"DelayedPit";
const char* const kFallingName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.features.Chasm$Falling";
const char* const kChasmName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.features.Chasm";
const char* const kCrippleName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Cripple";
const char* const kBleedingName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Bleeding";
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

// ---------------------------------------------------------------------------
// Level/world scaffolding
// ---------------------------------------------------------------------------

class TestLevel : public levels::Level {
public:
	const char* javaClassName() const override {
		return "com.shatteredpixel.shatteredpixeldungeon.levels."
		       "TestChasmPitfallLevel";
	}

	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
};

// Saves/restores every Dungeon static these cases touch. Actor::clear() makes
// findChar() deterministic per case.
struct WorldScope {
	spd::Ref<levels::Level> oldLevel;
	spd::Ref<actors::hero::Hero> oldHero;
	int32_t oldDepth;
	int32_t oldBranch;
	spd::game::com::watabou::utils::SparseArray<
		spd::ArrayList<spd::Ref<items::Item>>>
		oldDroppedItems;

	WorldScope()
	    : oldLevel(spdn::Dungeon::level), oldHero(spdn::Dungeon::hero),
	      oldDepth(spdn::Dungeon::depth),
	      oldBranch(spdn::Dungeon::branch),
	      oldDroppedItems(spdn::Dungeon::droppedItems) {
		actors::Actor::clear();
		spdn::Dungeon::level = nullptr;
		spdn::Dungeon::hero = nullptr;
		spdn::Dungeon::setHeroCharProvider(nullptr);
		spdn::Dungeon::depth = 0;
		spdn::Dungeon::branch = 0;
		spdn::Dungeon::droppedItems.clear();
	}

	~WorldScope() {
		actors::Actor::clear();
		spdn::Dungeon::level = oldLevel;
		spdn::Dungeon::hero = oldHero;
		spdn::Dungeon::setHeroCharProvider(nullptr);
		spdn::Dungeon::depth = oldDepth;
		spdn::Dungeon::branch = oldBranch;
		spdn::Dungeon::droppedItems = oldDroppedItems;
	}
};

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

// A Hero whose damage() is captured instead of applied: Hero::damage's
// flash branch is still a loud unported refusal, and this test is about
// Chasm's call, not about Hero's combat tail.
class ProbeHero : public actors::hero::Hero {
public:
	int32_t lastDamage = -1;
	const char* lastSource = nullptr;

	void damage(int32_t dmg, const actors::Char::DamageSource& src) override {
		lastDamage = dmg;
		lastSource = src.className;
	}

	const char* javaClassName() const override {
		return "com.shatteredpixel.shatteredpixeldungeon.actors.hero."
		       "TestProbeHero";
	}
};

spd::Ref<ProbeHero> installHero(int pos) {
	const spd::Ref<ProbeHero> hero = spd::makeRef<ProbeHero>();
	hero->pos = pos;
	spdn::Dungeon::hero = hero;
	spdn::Dungeon::setHeroCharProvider([]() -> actors::Char* {
		return spdn::Dungeon::hero.get();
	});
	actors::Actor::add(hero);
	return hero;
}

spd::Ref<mobs::Rat> addRat(int pos) {
	const spd::Ref<mobs::Rat> rat = spd::makeRef<mobs::Rat>();
	rat->pos = pos;
	actors::Actor::add(rat);
	return rat;
}

// A Rat whose die() is recorded instead of running Mob::die's unported
// Badges tail (the prolonged HazardAssistTracker makes that branch fatal).
class ProbeMob : public mobs::Rat {
public:
	bool died = false;

	void die() override {
		died = true;
		HP = 0;
	}

	const char* javaClassName() const override {
		return "com.shatteredpixel.shatteredpixeldungeon.actors.mobs."
		       "TestProbeMob";
	}
};

spd::Ref<ProbeMob> addProbeMob(int pos) {
	const spd::Ref<ProbeMob> mob = spd::makeRef<ProbeMob>();
	mob->pos = pos;
	actors::Actor::add(mob);
	return mob;
}

spd::Ref<items::Heap> addHeap(levels::Level& level, int pos,
                             items::Heap::Type type = items::Heap::Type::HEAP) {
	const spd::Ref<items::Heap> heap = spd::makeRef<items::Heap>();
	heap->pos = pos;
	heap->type = type;
	level.heaps.put(pos, heap);
	return heap;
}

// ---------------------------------------------------------------------------
// Chasm
// ---------------------------------------------------------------------------

void testMobFallDead() {
	WorldScope world;
	installLevel();
	const spd::Ref<mobs::Rat> rat = addRat(24);
	rat->HP = 0;

	features::Chasm::mobFall(rat);
	check(rat->buff(kHazardAssistTrackerName) == nullptr,
	      "a dead mob gets no hazard tracker");
}

void testMobFallAlive() {
	WorldScope world;
	installLevel();
	const spd::Ref<ProbeMob> mob = addProbeMob(24);

	features::Chasm::mobFall(mob);

	check(mob->died, "a live mob is killed by mobFall");
	check(mob->buff(kHazardAssistTrackerName) != nullptr,
	      "mobFall prolongs Trap.HazardAssistTracker first");
}

void testHeroLand() {
	WorldScope world;
	installLevel();
	const spd::Ref<ProbeHero> hero = installHero(24);
	hero->HT = 20;
	hero->HP = 20;

	features::Chasm::heroLand();

	// HT=20, HP=20: bleed = round(20 / (6 + 6*1)) = round(1.666) = 2.
	check(hero->buff(kCrippleName) != nullptr, "heroLand prolongs Cripple");
	const spd::Ref<buffs::Bleeding> bleeding = std::static_pointer_cast<
		buffs::Bleeding>(hero->buff(kBleedingName));
	check(bleeding != nullptr, "heroLand affects Bleeding");
	check(std::strcmp(hero->lastSource, kChasmName) == 0,
	      "the fall damage source is Chasm");
	// max(HP/2, NormalIntRange(HP/2, HT/4)) = max(10, 6..10) = 10.
	check(hero->lastDamage == 10, "the fall damage is max(HP/2, ...)");
}

void testFalling() {
	WorldScope world;
	installLevel();
	const spd::Ref<ProbeHero> hero = installHero(24);
	hero->HT = 20;
	hero->HP = 20;

	const spd::Ref<features::Chasm::Falling> falling =
		buffs::Buff::affect<features::Chasm::Falling>(hero, kFallingName);
	check(falling->actPriority() == actors::Actor::VFX_PRIO,
	      "Falling runs at VFX priority");

	const bool more = falling->act();
	check(more, "Falling::act returns true");
	check(hero->buff(kFallingName) == nullptr, "Falling detaches after acting");
	check(hero->lastDamage == 10, "Falling::act lands the hero via heroLand");
}

// ---------------------------------------------------------------------------
// PitfallTrap
// ---------------------------------------------------------------------------

spd::Ref<traps::PitfallTrap::DelayedPit> activatePitfall(
	levels::Level& level, const spd::Ref<ProbeHero>& hero) {
	(void)level;
	const spd::Ref<traps::PitfallTrap> trap =
		spd::makeRef<traps::PitfallTrap>();
	trap->set(24);  // (3,3)
	trap->activate();
	return std::static_pointer_cast<traps::PitfallTrap::DelayedPit>(
		hero->buff(kDelayedPitName));
}

void testPitfallActivate() {
	WorldScope world;
	installLevel();
	const spd::Ref<ProbeHero> hero = installHero(10);  // (3,1): not the trap
	spdn::Dungeon::depth = 1;
	spdn::Dungeon::branch = 0;

	traps::PitfallTrap fields;
	check(fields.color == traps::Trap::RED, "PitfallTrap color is RED");
	check(fields.shape == traps::Trap::DIAMOND, "PitfallTrap shape is DIAMOND");

	const spd::Ref<traps::PitfallTrap::DelayedPit> pit = activatePitfall(
		*spdn::Dungeon::level, hero);
	check(pit != nullptr, "activate appends DelayedPit to the hero");
	if (!pit) return;
	check(pit->depth == 1, "DelayedPit captures the depth");
	check(pit->branch == 0, "DelayedPit captures the branch");
	check(pit->positions.size() == 9,
	      "all nine neighbours of an open cell are collected");
	check(pit->positions[0] == 16 && pit->positions[4] == 24 &&
	          pit->positions[8] == 32,
	      "the collected positions are NEIGHBOURS9 around the trap");
	check(pit->revivePersists, "DelayedPit survives revive");
}

void testDelayedPitHeap() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel();
	const spd::Ref<ProbeHero> hero = installHero(10);
	spdn::Dungeon::depth = 1;
	spdn::Dungeon::branch = 0;

	const spd::Ref<traps::PitfallTrap::DelayedPit> pit = activatePitfall(
		*level, hero);
	check(pit != nullptr, "activate appends DelayedPit to the hero");
	if (!pit) return;

	const spd::Ref<items::Heap> heap = addHeap(*level, 24);
	const spd::Ref<items::Item> item = spd::makeRef<items::Item>();
	heap->items.add(item);
	const spd::Ref<items::Heap> shop =
		addHeap(*level, 25, items::Heap::Type::FOR_SALE);

	const bool more = pit->act();

	check(more, "act returns true when the hero does not fall");
	check(hero->buff(kDelayedPitName) == nullptr, "DelayedPit detaches");
	check(level->heaps.get(24) == nullptr, "the plain heap is removed");
	check(shop != nullptr && level->heaps.get(25) == shop,
	      "a FOR_SALE heap is left alone");

	spd::ArrayList<spd::Ref<items::Item>>* const dropped =
		spdn::Dungeon::droppedItems.find(spdn::Dungeon::depth + 1);
	check(dropped != nullptr && dropped->size() == 1 &&
	          dropped->get(0) == item,
	      "the heap's item is dropped to the next depth");
}

void testDelayedPitBundle() {
	traps::PitfallTrap::DelayedPit source;
	spd::ArrayList<int32_t> positions;
	positions.add(16);
	positions.add(24);
	positions.add(32);
	source.setPositions(positions);
	source.depth = 3;
	source.branch = 1;
	source.ignoreAllies = true;

	spd::Bundle bundle;
	source.storeInBundle(bundle);

	traps::PitfallTrap::DelayedPit restored;
	restored.restoreFromBundle(bundle);
	check(restored.positions.size() == 3 && restored.positions[0] == 16 &&
	          restored.positions[1] == 24 && restored.positions[2] == 32,
	      "bundle restores positions");
	check(restored.depth == 3, "bundle restores depth");
	check(restored.branch == 1, "bundle restores branch");
	check(restored.ignoreAllies, "bundle restores ignore_allies");
}

// ---------------------------------------------------------------------------
// Registry round-trips
// ---------------------------------------------------------------------------

void testRegistry() {
	for (const char* name : {kPitfallName, kDelayedPitName, kFallingName}) {
		spd::Class* const cls = spd::findClass(name);
		check(cls != nullptr, "the class is registered by hand");
		if (cls == nullptr) continue;
		const std::unique_ptr<spd::Bundlable> obj(cls->factory());
		check(obj != nullptr && std::strcmp(obj->javaClassName(), name) == 0,
		      "the registered factory constructs the class");
	}

	spd::Class* const pitClass = spd::findClass(kPitfallName);
	spd::Class* const pitBuffClass = spd::findClass(kDelayedPitName);
	if (pitClass == nullptr || pitBuffClass == nullptr) return;

	const std::unique_ptr<spd::Bundlable> trapObj(pitClass->factory());
	static_cast<traps::Trap*>(trapObj.get())->set(31);
	spd::Bundle trapBundle;
	trapObj->storeInBundle(trapBundle);
	const std::unique_ptr<spd::Bundlable> trapRestored(pitClass->factory());
	trapRestored->restoreFromBundle(trapBundle);
	check(static_cast<traps::Trap*>(trapRestored.get())->pos == 31,
	      "the PitfallTrap registry round-trip restores pos");

	const std::unique_ptr<spd::Bundlable> buffObj(pitBuffClass->factory());
	traps::PitfallTrap::DelayedPit* const pitBuff =
		static_cast<traps::PitfallTrap::DelayedPit*>(buffObj.get());
	spd::ArrayList<int32_t> positions;
	positions.add(24);
	pitBuff->setPositions(positions);
	pitBuff->depth = 2;
	pitBuff->branch = 0;
	pitBuff->ignoreAllies = true;
	spd::Bundle buffBundle;
	buffObj->storeInBundle(buffBundle);
	const std::unique_ptr<spd::Bundlable> buffRestored(
		pitBuffClass->factory());
	buffRestored->restoreFromBundle(buffBundle);
	const traps::PitfallTrap::DelayedPit* const pitRestored =
		static_cast<traps::PitfallTrap::DelayedPit*>(buffRestored.get());
	check(pitRestored->positions.size() == 1 &&
	          pitRestored->positions[0] == 24 && pitRestored->depth == 2 &&
	          pitRestored->ignoreAllies,
	      "the DelayedPit registry round-trip restores its fields");
}

// ---------------------------------------------------------------------------
// Fatal cases
// ---------------------------------------------------------------------------

void fatalHeroFallAlive() {
	WorldScope world;
	installLevel();
	const spd::Ref<ProbeHero> hero = installHero(24);
	hero->HT = 20;
	hero->HP = 20;
	features::Chasm::heroFall(24);
}

void fatalDelayedPitHeroFalls() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel();
	const spd::Ref<ProbeHero> hero = installHero(24);  // on the trap
	spdn::Dungeon::depth = 1;
	spdn::Dungeon::branch = 0;
	const spd::Ref<traps::PitfallTrap::DelayedPit> pit = activatePitfall(
		*level, hero);
	if (!pit) return;
	pit->act();  // herofell -> Chasm.heroFall -> unported InterlevelScene
}

struct Case {
	const char* name;
	void (*fn)();
};

const Case kFatalCases[] = {
	{"hero-fall-alive", fatalHeroFallAlive},
	{"delayed-pit-hero-falls", fatalDelayedPitHeroFalls},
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

const int kSurvived = 42;
const int kBadCase = 43;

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

	testMobFallDead();
	testMobFallAlive();
	testHeroLand();
	testFalling();
	testPitfallActivate();
	testDelayedPitHeap();
	testDelayedPitBundle();
	testRegistry();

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
	std::printf("test_chasm_pitfall: all %d checks passed\n", g_checks);
	return 0;
}
