// Unit tests for the Wave 24A NPC/Flock/Cone batch:
//   * actors.mobs.npcs.NPC
//   * actors.mobs.npcs.Sheep
//   * levels.traps.FlockTrap
//   * mechanics.ConeAOE
//
// WHAT THIS PINS
//  1. NPC's instance initializer: HP = HT = 1, EXP = 0, NEUTRAL, PASSIVE;
//     beckon() is a no-op (the C++ shadow); act() runs the PASSIVE state and
//     leaves the NPC in place; interact() is a virtual seam (a subclass
//     override is reached through an NPC&).
//  2. Sheep: the NPC defaults, the SheepSprite name, INFINITE_EVASION,
//     damage/add immunity, initialize()'s exact Random.Float(-2, 2) spend,
//     the "lifespan" save key (including Java's float-store/int-read
//     truncation), and act()'s HP = 0 + destroy().
//  3. FlockTrap: activate() spawns one Sheep per open cell in the radius-2
//     distance-map disc, skips pit cells, prolongs Trap.HazardAssistTracker on
//     a mob standing there, and triggers a trap registered on a spawn cell.
//  4. ConeAOE: the core ray is copied, every ray carries the requested
//     collision params and stays inside the map, `cells` covers every ray's
//     sub-path past the source, outer rays are a subset of rays, a 0-degree
//     cone is one ray, maxDist clamps the cone, and the result is
//     deterministic.
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "TestLevel.h"
#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Rat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/NPC.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/Sheep.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/FlockTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/Trap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/ConeAOE.h"
#include "game/com/watabou/utils/PointF.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace game =
	spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace mobs = actors::mobs;
namespace npcs = mobs::npcs;
namespace traps = game::levels::traps;
namespace mechanics = game::mechanics;
namespace watabou = spd::game::com::watabou::utils;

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

void checkFloat(float got, float want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what,
		             static_cast<double>(got), static_cast<double>(want));
		++g_failures;
	}
}

void resetWorld() {
	actors::Actor::clear();
	game::Dungeon::level = nullptr;
	game::Dungeon::hero = nullptr;
	game::Dungeon::setHeroCharProvider(nullptr);
	mobs::Mob::clearHeldAllies();
	watabou::Random::resetGenerators();
}

int cell(int x, int y, int w) { return x + y * w; }

spd::Ref<testmobs::TestLevel> makeOpenLevel(int w, int h) {
	spd::Ref<testmobs::TestLevel> level = spd::makeRef<testmobs::TestLevel>();
	testmobs::makeOpen(*level, w, h);
	game::Dungeon::level = level;
	return level;
}

// A concrete NPC: NPC itself is abstract (javaClassName is pure), exactly like
// Java's `abstract class NPC`.
class TestNPC : public npcs::NPC {
public:
	const char* javaClassName() const override { return "com.testmobs.TestNPC"; }
	bool interact(Char* c) override {
		lastInteractTarget = c;
		return false;
	}
	Char* lastInteractTarget = nullptr;
};

// A concrete trap that records what activate() observed.
class CountingTrap : public traps::Trap {
public:
	int activations = 0;
	bool wasActiveAtActivate = false;

	void activate() override {
		++activations;
		wasActiveAtActivate = active;
	}
};

// Trap is abstract, so the test's concrete subclass stands in for it in the
// registry (the test_trap.cpp pattern). Its inherited javaClassName() matches
// the key, so Bestiary.setSeen(t.getClass()) has a class to record.
const bool kCountingTrapRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.Trap",
	CountingTrap);

// ---------------------------------------------------------------------------
// 1. NPC
// ---------------------------------------------------------------------------

void testNPCDefaultsAndBeckon() {
	resetWorld();
	const spd::Ref<TestNPC> npc = spd::makeRef<TestNPC>();

	checkEq(npc->HP, 1, "NPC HP");
	checkEq(npc->HT, 1, "NPC HT");
	checkEq(npc->EXP, 0, "NPC EXP");
	check(npc->alignment == actors::Char::Alignment::NEUTRAL,
	      "NPC alignment NEUTRAL");
	check(npc->state == npc->PASSIVE, "NPC state PASSIVE");
	check(npc->state != npc->SLEEPING, "NPC left Mob's SLEEPING state");

	// beckon() is the documented C++ shadow of the non-virtual Mob::beckon.
	npc->target = -1;
	npc->state = npc->WANDERING;
	npc->beckon(42);
	checkEq(npc->target, -1, "NPC::beckon leaves target alone");
	check(npc->state == npc->WANDERING, "NPC::beckon leaves state alone");

	// interact() is a virtual seam: the override is reached through NPC&.
	const spd::Ref<mobs::Rat> rat = spd::makeRef<mobs::Rat>();
	npcs::NPC& seam = *npc;
	check(!seam.interact(rat.get()), "NPC& dispatches to the subclass interact");
	check(npc->lastInteractTarget == rat.get(), "interact received the Char");
}

void testNPCActPassive() {
	resetWorld();
	const spd::Ref<testmobs::TestLevel> level = makeOpenLevel(9, 9);
	const spd::Ref<TestNPC> npc = spd::makeRef<TestNPC>();
	const int at = cell(4, 4, 9);
	npc->pos = at;
	// heroFOV true: the Bestiary line is skipped without a hero.
	level->heroFOV[static_cast<size_t>(at)] = 1;

	check(npc->act(), "NPC::act returns the PASSIVE state's true");
	checkEq(npc->pos, at, "PASSIVE NPC does not move");
}

// ---------------------------------------------------------------------------
// 2. Sheep
// ---------------------------------------------------------------------------

void testSheepDefaultsAndImmunities() {
	resetWorld();
	makeOpenLevel(9, 9);
	const spd::Ref<npcs::Sheep> sheep = spd::makeRef<npcs::Sheep>();
	sheep->pos = cell(3, 3, 9);

	checkEq(sheep->HP, 1, "Sheep HP");
	checkEq(sheep->HT, 1, "Sheep HT");
	checkEq(sheep->EXP, 0, "Sheep EXP");
	check(sheep->alignment == actors::Char::Alignment::NEUTRAL,
	      "Sheep alignment NEUTRAL");
	check(sheep->state == sheep->PASSIVE, "Sheep state PASSIVE");
	check(sheep->spriteClass != nullptr &&
	          std::strcmp(sheep->spriteClass,
	                      "com.shatteredpixel.shatteredpixeldungeon.sprites."
	                      "SheepSprite") == 0,
	      "Sheep spriteClass");
	checkFloat(sheep->lifespan, 0.0f, "Sheep lifespan starts at 0");

	checkEq(sheep->defenseSkill(nullptr), actors::Char::INFINITE_EVASION,
	        "Sheep defenseSkill is INFINITE_EVASION");

	// damage() does nothing.
	sheep->damage(7, actors::Char::DamageSource("com.testmobs.TestSource"));
	checkEq(sheep->HP, 1, "Sheep ignores damage");

	// add() refuses every buff.
	spd::Ref<actors::buffs::Buff> noBuff;
	check(!sheep->add(noBuff), "Sheep::add returns false");
	check(sheep->buffs().isEmpty(), "Sheep attached no buff");
}

void testSheepInitializeAndSave() {
	resetWorld();
	const spd::Ref<npcs::Sheep> sheep = spd::makeRef<npcs::Sheep>();

	const int64_t seed = 0x5eed1234;
	watabou::Random::pushGenerator(seed);
	// Replay the single draw initialize() consumes, then take the draw after
	// it: that is the value the replayed generator must produce next.
	watabou::Random::Float();
	const float nextExpected = watabou::Random::Float();
	watabou::Random::popGenerator();

	watabou::Random::pushGenerator(seed);
	sheep->initialize(6.0f);
	const float nextGot = watabou::Random::Float();
	watabou::Random::popGenerator();

	checkFloat(sheep->lifespan, 6.0f, "initialize stores the lifespan");
	check(nextGot == nextExpected,
	      "initialize consumes exactly one Random.Float draw");
	check(sheep->cooldown() >= 4.0f && sheep->cooldown() <= 8.0f,
	      "initialize spends lifespan + Random.Float(-2,2)");

	// The save key round-trips a whole-number lifespan...
	spd::Bundle bundle;
	sheep->storeInBundle(bundle);
	check(bundle.contains("lifespan"), "Sheep writes the lifespan key");
	const spd::Ref<npcs::Sheep> restored = spd::makeRef<npcs::Sheep>();
	restored->restoreFromBundle(bundle);
	checkFloat(restored->lifespan, 6.0f, "lifespan round-trips");

	// ...and Java's getInt() on the stored float truncates a fraction.
	sheep->lifespan = 6.75f;
	spd::Bundle fractional;
	sheep->storeInBundle(fractional);
	const spd::Ref<npcs::Sheep> truncated = spd::makeRef<npcs::Sheep>();
	truncated->restoreFromBundle(fractional);
	checkFloat(truncated->lifespan, 6.0f,
	           "Java's float-store/int-read truncates 6.75 to 6");
}

void testSheepActDisappears() {
	resetWorld();
	const spd::Ref<testmobs::TestLevel> level = makeOpenLevel(9, 9);
	const spd::Ref<npcs::Sheep> sheep = spd::makeRef<npcs::Sheep>();
	const int at = cell(4, 4, 9);
	sheep->pos = at;
	level->mobs.add(sheep);
	actors::Actor::add(sheep);

	check(sheep->act(), "Sheep::act returns true");
	checkEq(sheep->HP, 0, "Sheep::act sets HP = 0");
	check(!level->mobs.contains(sheep), "Sheep::act destroys the mob");
	check(!actors::Actor::all().contains(sheep),
	      "Sheep::act removes the actor from the scheduler");
}

void testSheepInteractNonHero() {
	resetWorld();
	makeOpenLevel(9, 9);
	const spd::Ref<npcs::Sheep> sheep = spd::makeRef<npcs::Sheep>();
	const spd::Ref<mobs::Rat> rat = spd::makeRef<mobs::Rat>();
	const float before = sheep->cooldown();
	check(sheep->interact(rat.get()), "Sheep::interact returns true");
	checkFloat(sheep->cooldown(), before,
	           "a non-hero interact does not spend the sheep");
}

// ---------------------------------------------------------------------------
// 3. FlockTrap
// ---------------------------------------------------------------------------

int countSheep(const spd::Ref<testmobs::TestLevel>& level) {
	int n = 0;
	for (const spd::Ref<mobs::Mob>& mob : level->mobs) {
		if (std::strcmp(mob->javaClassName(),
		                "com.shatteredpixel.shatteredpixeldungeon.actors.mobs."
		                "npcs.Sheep") == 0) {
			++n;
		}
	}
	return n;
}

void testFlockTrapSpawnsSheep() {
	resetWorld();
	const spd::Ref<testmobs::TestLevel> level = makeOpenLevel(9, 9);
	const spd::Ref<traps::FlockTrap> trap = spd::makeRef<traps::FlockTrap>();
	const int at = cell(4, 4, 9);
	trap->set(at);
	trap->activate();

	// 8-connected BFS from the centre with limit 2 -> the 5x5 disc.
	checkEq(level->mobs.size(), 25, "FlockTrap spawns in the radius-2 disc");
	checkEq(countSheep(level), 25, "every spawned mob is a Sheep");

	bool initialized = true;
	bool inDisc = true;
	for (const spd::Ref<mobs::Mob>& mob : level->mobs) {
		const auto* sheep = static_cast<const npcs::Sheep*>(mob.get());
		initialized = initialized && sheep->lifespan == 6.0f;
		const int x = sheep->pos % 9;
		const int y = sheep->pos / 9;
		inDisc = inDisc && std::abs(x - 4) <= 2 && std::abs(y - 4) <= 2;
	}
	check(initialized, "every sheep was initialized(6)");
	check(inDisc, "every sheep is inside the disc");
}

void testFlockTrapSkipsPitAndAssistsMob() {
	resetWorld();
	const spd::Ref<testmobs::TestLevel> level = makeOpenLevel(9, 9);

	// A chasm: still reachable for the distance map (avoid, not solid), but
	// the spawn condition's pit check rejects it.
	const int pitCell = cell(5, 4, 9);
	level->map[static_cast<size_t>(pitCell)] = game::levels::Terrain::CHASM;
	level->buildFlagMaps();

	// A mob on another spawn cell gets the hazard-assist tracker.
	const spd::Ref<mobs::Rat> rat = spd::makeRef<mobs::Rat>();
	const int ratCell = cell(4, 4, 9);
	rat->pos = ratCell;
	actors::Actor::add(rat);

	const spd::Ref<traps::FlockTrap> trap = spd::makeRef<traps::FlockTrap>();
	trap->set(ratCell);
	trap->activate();

	// 25 cells in the radius-2 disc, minus the chasm and the rat's cell.
	checkEq(countSheep(level), 23, "pit and mob cells spawn no sheep");
	check(rat->buff("com.shatteredpixel.shatteredpixeldungeon.levels.traps."
	                "Trap$HazardAssistTracker") != nullptr,
	      "a mob in the disc gets HazardAssistTracker");
}

void testFlockTrapTriggersTrap() {
	resetWorld();
	const spd::Ref<testmobs::TestLevel> level = makeOpenLevel(9, 9);

	const int trapCell = cell(5, 5, 9);
	const spd::Ref<CountingTrap> target = spd::makeRef<CountingTrap>();
	target->set(trapCell);
	level->traps.put(trapCell, target);

	const spd::Ref<traps::FlockTrap> flock = spd::makeRef<traps::FlockTrap>();
	flock->set(cell(4, 4, 9));
	flock->activate();

	checkEq(target->activations, 1, "the trap on a spawn cell activated");
	check(target->visible, "the trap was revealed");
	check(!target->active, "disarmedByActivation disarmed it");
	check(!target->wasActiveAtActivate,
	      "activate() ran after disarm()");
	checkEq(level->map[static_cast<size_t>(trapCell)],
	        game::levels::Terrain::INACTIVE_TRAP,
	        "the map cell became INACTIVE_TRAP");
}

// ---------------------------------------------------------------------------
// 4. ConeAOE
// ---------------------------------------------------------------------------

void testConeAOEGeometry() {
	resetWorld();
	const spd::Ref<testmobs::TestLevel> level = makeOpenLevel(9, 9);
	const int from = cell(4, 4, 9);
	const int to = cell(4, 2, 9);
	const mechanics::Ballistica core(from, to, mechanics::Ballistica::PROJECTILE);
	const mechanics::ConeAOE cone(core, 60.0f);

	check(cone.coreRay.sourcePos.has_value() &&
	          *cone.coreRay.sourcePos == from,
	      "coreRay keeps the source");
	check(cone.coreRay.collisionPos.has_value() &&
	          *cone.coreRay.collisionPos == to,
	      "coreRay keeps the collision");
	check(!cone.rays.isEmpty(), "the cone has rays");
	check(!cone.outerRays.isEmpty(), "the cone has outer rays");
	check(cone.outerRays.size() <= cone.rays.size(),
	      "outer rays are a subset of rays");
	check(!cone.cells.isEmpty(), "the cone has cells");
	check(!cone.cells.contains(from), "the source is never in cells");

	bool insideMap = true;
	bool sameParams = true;
	bool coveredByCells = true;
	for (const mechanics::Ballistica& ray : cone.rays) {
		sameParams = sameParams && ray.collisionProperties.has_value() &&
		             *ray.collisionProperties ==
		                 mechanics::Ballistica::PROJECTILE;
		for (const int32_t c : ray.path) {
			insideMap = insideMap && level->insideMap(c);
		}
		for (const int32_t c : ray.subPath(1, ray.dist)) {
			coveredByCells = coveredByCells && cone.cells.contains(c);
		}
	}
	check(insideMap, "every ray stays inside the map");
	check(sameParams, "every ray carries the requested collision params");
	check(coveredByCells, "cells covers every ray's sub-path past the source");

	bool outerInRays = true;
	for (const mechanics::Ballistica& outer : cone.outerRays) {
		bool found = false;
		for (const mechanics::Ballistica& ray : cone.rays) {
			found = found || (ray.sourcePos == outer.sourcePos &&
			                  ray.collisionPos == outer.collisionPos);
		}
		outerInRays = outerInRays && found;
	}
	check(outerInRays, "every outer ray is also in rays");

	// Determinism: the same inputs rebuild the same cell set.
	const mechanics::ConeAOE again(core, 60.0f);
	bool sameCells = again.cells.size() == cone.cells.size();
	for (const int32_t c : cone.cells) {
		sameCells = sameCells && again.cells.contains(c);
	}
	check(sameCells, "ConeAOE is deterministic");
}

void testConeAOESmallAndClamped() {
	resetWorld();
	const spd::Ref<testmobs::TestLevel> level = makeOpenLevel(9, 9);
	const int from = cell(4, 4, 9);

	// A short core ray (radius 1.5 < 4) with a 0-degree arc: exactly one scan
	// point, so exactly one ray, and it is an outer ray.
	const mechanics::Ballistica shortCore(
		from, cell(4, 3, 9), mechanics::Ballistica::WONT_STOP);
	const mechanics::ConeAOE narrow(shortCore, 0.0f);
	checkEq(narrow.rays.size(), 1, "0-degree cone casts one ray");
	checkEq(narrow.outerRays.size(), 1, "0-degree cone's ray is an outer ray");
	check(narrow.cells.contains(cell(4, 3, 9)) ||
	          !narrow.cells.isEmpty(),
	      "0-degree cone fills cells from its ray");

	// maxDist clamps the cone: with STOP_TARGET every ray ends at the target
	// cell, which must stay near the source (the unclamped cone would reach
	// the far corner of the map).
	const int farCell = cell(8, 8, 9);
	const mechanics::Ballistica longCore(from, farCell,
	                                     mechanics::Ballistica::STOP_TARGET);
	const mechanics::ConeAOE clamped(longCore, 2.0f, 90.0f,
	                                 mechanics::Ballistica::STOP_TARGET);
	check(!clamped.rays.isEmpty(), "clamped cone has rays");
	bool staysNear = true;
	for (const mechanics::Ballistica& ray : clamped.rays) {
		if (!ray.collisionPos.has_value()) {
			staysNear = false;
			continue;
		}
		const watabou::Point p = level->cellToPoint(*ray.collisionPos);
		const watabou::Point s = level->cellToPoint(from);
		staysNear = staysNear && std::abs(p.x - s.x) <= 4 &&
		            std::abs(p.y - s.y) <= 4;
	}
	check(staysNear, "maxDist keeps every ray's target near the source");
}

}  // namespace

int main() {
	testNPCDefaultsAndBeckon();
	testNPCActPassive();
	testSheepDefaultsAndImmunities();
	testSheepInitializeAndSave();
	testSheepActDisappears();
	testSheepInteractNonHero();
	testFlockTrapSpawnsSheep();
	testFlockTrapSkipsPitAndAssistsMob();
	testFlockTrapTriggersTrap();
	testConeAOEGeometry();
	testConeAOESmallAndClamped();

	resetWorld();
	std::printf("%d checks, %d failure(s)\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
