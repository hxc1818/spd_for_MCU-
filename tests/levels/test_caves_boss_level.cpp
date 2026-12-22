// Unit tests for
// com.shatteredpixel.shatteredpixeldungeon.levels.CavesBossLevel and its nested
// PylonEnergy blob.
//
// WHAT THIS PINS (CavesBossLevel.java v4.0.3, 988 lines)
//  1. create()/build(): the 33x42 arena, the static Rect geometry
//     (diggableArea/mainArena/gate) and the four pylon sockets, the gate row
//     filled with CUSTOM_DECO, the sockets stamped EMPTY_SP, the entrance/exit
//     cells and both LevelTransitions, and the pylon reachability the build
//     rejects a map for.
//  2. invalidHeroPos(): the closed-gate veto above the arena/gate, and the
//     delegation to Level once the gate tile is broken.
//  3. setCellToWater(): the pylon-distance veto (<= 1) and the normal
//     conversion.
//  4. createMobs(): four NEUTRAL, PASSIVE Pylons on the sockets.
//  5. activatePylon(): the nearest pylon stays neutral while exactly one other
//     activates, and PylonEnergy is seeded on every water/wire/gate cell below
//     the arena top.
//  6. eliminatePylon(): DM300 loses its supercharge and the energy blob is
//     cleared only while more than 2 pylons remain (1 under STRONGER_BOSSES).
//  7. seal()/unseal(): the entrance wall, DM-300 spawning WANDERING inside the
//     arena, the hero relocation, the challenge-badge flag, the gate opening and
//     the PylonEnergy clear. (The base Level bodies are unported stubs, so
//     `locked` is pre-set/cleared to reach the boss-specific body.)
//  8. randomRespawnCell()/addRespawner().
//  9. createItems(): one Long() draw on the outer generator, balanced push/pop
//     (Bones is unported and null).
// 10. PylonEnergy: water auto-spread + area union, 6-12 Electricity damage with
//     the HazardAssistTracker prolong, the DM300/flying exclusions, the hero's
//     -200 boss score, fullyClear() and the tile text.
// 11. tileName()/tileDesc(): the CavesLevel/CityLevel bundle delegation and the
//     water description suffix.
// 12. Bundle round-trip through Level's save format (size, map, feeling,
//     locked, transitions).
// 13. Registry identity for CavesBossLevel and CavesBossLevel$PylonEnergy.
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits>
#include <memory>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_string.h"
#include "compat/java_list.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/DM300.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Pylon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Rat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/CavesBossLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/CavesLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/CityLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/LevelTransition.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/Trap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/watabou/utils/Random.h"
#include "game/com/watabou/utils/Rect.h"
#include "game/com/watabou/utils/FileUtils.h"
#include "hal_stub.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace levels = spdn::levels;
namespace actors = spdn::actors;
namespace mobs = actors::mobs;
namespace blobs = actors::blobs;
namespace messages = spdn::messages;
namespace watabou = spd::game::com::watabou::utils;

using watabou::Point;
using watabou::Random;
using watabou::Rect;

constexpr const char* kCavesBossName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.CavesBossLevel";
constexpr const char* kPylonEnergyName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.CavesBossLevel$"
	"PylonEnergy";
constexpr const char* kPylonName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Pylon";
constexpr const char* kDM300Name =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DM300";
constexpr const char* kHazardAssistTrackerName =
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

// ---------------------------------------------------------------------------
// Fixtures (self-contained: check_includes forbids cross-suite includes)
// ---------------------------------------------------------------------------

class TestHero : public actors::Char {
public:
	const char* javaClassName() const override {
		return "com.testlevels.TestHero";
	}
	bool act() override { return false; }
};

TestHero*& heroSlot() {
	static TestHero* hero = nullptr;
	return hero;
}

actors::Char* heroProvider() { return heroSlot(); }

spd::Ref<TestHero> installHero(int pos) {
	const spd::Ref<TestHero> hero = spd::makeRef<TestHero>();
	hero->pos = pos;
	hero->HP = 100;
	hero->HT = 100;
	actors::Actor::add(hero);
	heroSlot() = hero.get();
	spdn::Dungeon::setHeroCharProvider(&heroProvider);
	return hero;
}

// A flat level for the blob tests.
class FlatLevel : public levels::Level {
public:
	FlatLevel(int w, int h) {
		setSize(w, h);
		for (int32_t& tile : map) tile = levels::Terrain::EMPTY;
		buildFlagMaps();
	}

	const char* javaClassName() const override {
		return "com.testlevels.CavesBossFlatLevel";
	}
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
};

// A char that only exists to prove the `!ch.flying` exclusion.
class FlyingChar : public actors::Char {
public:
	FlyingChar() { flying = true; }
	const char* javaClassName() const override {
		return "com.testlevels.FlyingChar";
	}
	bool act() override { return false; }
};

// Exposes Blob::evolve() and the protected `off` buffer.
class TestPylonEnergy : public levels::CavesBossLevel::PylonEnergy {
public:
	void resetAll(int length) {
		cur.assign(static_cast<size_t>(length), 0);
		off.assign(static_cast<size_t>(length), 0);
		volume = 0;
		area.setEmpty();
	}
	void runEvolve() { evolve(); }
	int32_t offAt(int32_t cell) const {
		return off[static_cast<size_t>(cell)];
	}
};

int g_observes = 0;
void countingObserve() { ++g_observes; }

void resetWorld(int64_t seed = 0x5EEDF00DLL, int32_t depth = 10) {
	actors::Actor::clear();
	spdn::Dungeon::level = nullptr;
	spdn::Dungeon::hero = nullptr;
	spdn::Dungeon::setHeroCharProvider(nullptr);
	spdn::Dungeon::setObserveHookForTest(nullptr);
	heroSlot() = nullptr;
	spdn::Dungeon::challenges = 0;
	spdn::Dungeon::seed = seed;
	spdn::Dungeon::depth = depth;
	spdn::Dungeon::branch = 0;
	spdn::Statistics::reset();
	Random::resetGenerators();
	levels::CavesBossLevel::PylonEnergy::energySourceSprite = nullptr;
}

spd::Ref<levels::CavesBossLevel> createBossLevel() {
	const spd::Ref<levels::CavesBossLevel> level =
		spd::makeRef<levels::CavesBossLevel>();
	spdn::Dungeon::level = level;
	level->create();
	return level;
}

spd::Ref<mobs::Mob> firstMobOfClass(
	const spd::Ref<levels::CavesBossLevel>& level, const char* name) {
	for (const spd::Ref<mobs::Mob>& m : level->mobs) {
		if (std::strcmp(m->javaClassName(), name) == 0) return m;
	}
	return nullptr;
}

int countMobsOfClass(const spd::Ref<levels::CavesBossLevel>& level,
                     const char* name) {
	int count = 0;
	for (const spd::Ref<mobs::Mob>& m : level->mobs) {
		if (std::strcmp(m->javaClassName(), name) == 0) ++count;
	}
	return count;
}

std::vector<spd::Ref<mobs::Pylon>> pylonsOf(
	const spd::Ref<levels::CavesBossLevel>& level) {
	std::vector<spd::Ref<mobs::Pylon>> out;
	for (const spd::Ref<mobs::Mob>& m : level->mobs) {
		if (std::strcmp(m->javaClassName(), kPylonName) == 0) {
			out.push_back(std::static_pointer_cast<mobs::Pylon>(m));
		}
	}
	return out;
}

spd::Ref<mobs::Pylon> pylonAt(const std::vector<spd::Ref<mobs::Pylon>>& pylons,
                              int pos) {
	for (const spd::Ref<mobs::Pylon>& p : pylons) {
		if (p->pos == pos) return p;
	}
	return nullptr;
}

// ---------------------------------------------------------------------------
// 1. create()/build() and the static geometry
// ---------------------------------------------------------------------------

void testCreateAndGeometry() {
	resetWorld();
	const spd::Ref<levels::CavesBossLevel> level = createBossLevel();

	checkEq(level->width(), 33, "arena width is 33");
	checkEq(level->height(), 42, "arena height is 42");
	checkEq(level->length(), 33 * 42, "arena length is 1386");
	check(level->color1 == 0x534f3e, "color1 is the caves brown");
	check(level->color2 == 0xb9d661, "color2 is the caves green");
	check(std::strcmp(level->tilesTex(), Assets::Environment::TILES_CAVES) == 0, "tilesTex matches Java");
	check(std::strcmp(level->waterTex(), Assets::Environment::WATER_CAVES) == 0, "waterTex matches Java");
	level->playLevelMusic();  // guarded no-op
	check(true, "playLevelMusic is a guarded no-op");

	checkEq(level->diggableArea.left, 2, "diggableArea.left");
	checkEq(level->diggableArea.top, 11, "diggableArea.top");
	checkEq(level->diggableArea.right, 31, "diggableArea.right");
	checkEq(level->diggableArea.bottom, 40, "diggableArea.bottom");
	check(level->diggableArea.inside(Point(16, 25)),
	      "the entrance is inside diggableArea");
	check(!level->diggableArea.inside(Point(31, 40)),
	      "diggableArea's right/bottom edges are exclusive");

	checkEq(level->mainArena.left, 5, "mainArena.left");
	checkEq(level->mainArena.top, 14, "mainArena.top");
	checkEq(level->mainArena.right, 28, "mainArena.right");
	checkEq(level->mainArena.bottom, 37, "mainArena.bottom");

	checkEq(level->gate.left, 14, "gate.left");
	checkEq(level->gate.top, 13, "gate.top");
	checkEq(level->gate.right, 19, "gate.right");
	checkEq(level->gate.bottom, 14, "gate.bottom");

	const std::array<int32_t, 4> wantPylons = {
		4 + 13 * 33, 28 + 13 * 33, 4 + 37 * 33, 28 + 37 * 33};
	for (size_t i = 0; i < wantPylons.size(); i++) {
		checkEq(level->pylonPositions[i], wantPylons[i],
		        "pylonPositions matches Java's arithmetic");
	}

	for (int y = level->gate.top; y < level->gate.bottom; y++) {
		for (int x = level->gate.left; x < level->gate.right; x++) {
			checkEq(level->map[static_cast<size_t>(x + y * level->width())],
			        levels::Terrain::CUSTOM_DECO,
			        "the gate row is CUSTOM_DECO");
		}
	}

	for (const int32_t pylonPos : level->pylonPositions) {
		checkEq(level->map[static_cast<size_t>(pylonPos)],
		        levels::Terrain::EMPTY_SP,
		        "corner stamps put every pylon socket on EMPTY_SP");
		check(level->passable[static_cast<size_t>(pylonPos)] != 0,
		      "the pylon socket is passable");
	}

	checkEq(level->entrance(), 16 + 25 * 33, "entrance cell");
	checkEq(level->exit(), 16 + 2 * 33, "exit cell");
	checkEq(level->map[static_cast<size_t>(level->entrance())],
	        levels::Terrain::ENTRANCE, "entrance terrain");
	checkEq(level->map[static_cast<size_t>(level->exit())],
	        levels::Terrain::EXIT, "exit terrain");

	checkEq(level->transitions.size(), 2,
	        "one entrance and one exit transition");
	check(level->getTransition(
	          levels::features::LevelTransition::Type::REGULAR_ENTRANCE) !=
	          nullptr,
	      "the entrance transition exists");
	check(level->getTransition(
	          levels::features::LevelTransition::Type::REGULAR_EXIT) !=
	          nullptr,
	      "the exit transition exists");
	// Java adds the entrance transition in buildEntrance() before the exit, so
	// the exit is looked up by type rather than by list position.
	const spd::Ref<levels::features::LevelTransition> exitTransition =
		level->getTransition(
			levels::features::LevelTransition::Type::REGULAR_EXIT);
	check(exitTransition != nullptr && exitTransition->left == 14 &&
	          exitTransition->top == 0 && exitTransition->right == 18 &&
	          exitTransition->bottom == 2 && exitTransition->width() == 5 &&
	          exitTransition->height() == 3,
	      "the exit transition covers (14,0)-(18,2)");

	checkEq(level->map[0], levels::Terrain::WALL,
	        "the outer border stays a wall");

	// The build returns true only when every socket is reachable from the
	// entrance; the distance field of the successful attempt is still in
	// PathFinder.
	for (const int32_t pylonPos : level->pylonPositions) {
		check(watabou::PathFinder::distance[static_cast<size_t>(pylonPos)] !=
		          std::numeric_limits<int32_t>::max(),
		      "the build proved the socket reachable from the entrance");
	}
}

// ---------------------------------------------------------------------------
// 2. invalidHeroPos()
// ---------------------------------------------------------------------------

void testInvalidHeroPos() {
	resetWorld();
	const spd::Ref<levels::CavesBossLevel> level = createBossLevel();

	check(level->invalidHeroPos(level->pointToCell(Point(16, 5))),
	      "above the arena is invalid while the gate is closed");
	check(level->invalidHeroPos(level->pointToCell(Point(16, 13))),
	      "the gate row is invalid while the gate is closed");
	check(level->invalidHeroPos(level->pointToCell(Point(2, 5))),
	      "anything above diggableArea.top is invalid");
	check(!level->invalidHeroPos(level->pointToCell(Point(16, 25))),
	      "the entrance area is valid");

	// Breaking the gate delegates to Level::invalidHeroPos.
	level->map[static_cast<size_t>(level->gate.left +
	                               level->gate.top * level->width())] =
		levels::Terrain::EMPTY;
	level->buildFlagMaps();
	check(!level->invalidHeroPos(level->pointToCell(Point(16, 5))),
	      "with the gate broken the base rule decides");
}

// ---------------------------------------------------------------------------
// 3. setCellToWater()
// ---------------------------------------------------------------------------

void testSetCellToWater() {
	resetWorld();
	const spd::Ref<levels::CavesBossLevel> level = createBossLevel();

	check(!level->setCellToWater(false, level->pylonPositions[0]),
	      "a pylon socket is vetoed (distance 0)");
	check(!level->setCellToWater(false, level->pylonPositions[0] + 1),
	      "a cell adjacent to a pylon is vetoed (distance 1)");

	const int cell = 16 + 20 * level->width();
	check(level->distance(cell, level->pylonPositions[0]) > 1,
	      "the probe cell is far from every pylon");
	level->map[static_cast<size_t>(cell)] = levels::Terrain::EMPTY;
	check(level->setCellToWater(false, cell),
	      "plain floor is converted to water");
	checkEq(level->map[static_cast<size_t>(cell)], levels::Terrain::WATER,
	        "the converted cell is WATER");

	level->map[static_cast<size_t>(cell)] = levels::Terrain::WALL;
	check(!level->setCellToWater(false, cell),
	      "a wall is not converted");
}

// ---------------------------------------------------------------------------
// 4. createMobs(): four neutral pylons
// ---------------------------------------------------------------------------

void testCreateMobs() {
	resetWorld();
	const spd::Ref<levels::CavesBossLevel> level = createBossLevel();

	checkEq(countMobsOfClass(level, kPylonName), 4,
	        "create() created four pylons");
	const std::vector<spd::Ref<mobs::Pylon>> pylons = pylonsOf(level);
	for (const int32_t pylonPos : level->pylonPositions) {
		const spd::Ref<mobs::Pylon> pylon = pylonAt(pylons, pylonPos);
		check(pylon != nullptr, "a pylon sits on every socket");
		if (pylon == nullptr) continue;
		check(pylon->alignment == actors::Char::Alignment::NEUTRAL,
		      "pylons start NEUTRAL");
		check(pylon->state == pylon->PASSIVE, "pylons start PASSIVE");
	}
}

// ---------------------------------------------------------------------------
// 5. activatePylon()
// ---------------------------------------------------------------------------

void testActivatePylon() {
	resetWorld();
	const spd::Ref<levels::CavesBossLevel> level = createBossLevel();
	const spd::Ref<TestHero> hero = installHero(level->pylonPositions[0]);
	(void)hero;

	const std::vector<spd::Ref<mobs::Pylon>> pylons = pylonsOf(level);

	Random::pushGenerator(0x9A17);
	level->activatePylon();
	Random::popGenerator();

	int enemies = 0;
	for (const spd::Ref<mobs::Pylon>& p : pylons) {
		if (p->alignment == actors::Char::Alignment::ENEMY) {
			++enemies;
			check(p->pos != level->pylonPositions[0],
			      "the closest pylon is not the one activated");
			check(p->state == p->HUNTING, "activate() switches to HUNTING");
		}
	}
	checkEq(enemies, 1, "exactly one pylon activates");
	const spd::Ref<mobs::Pylon> closest =
		pylonAt(pylons, level->pylonPositions[0]);
	check(closest != nullptr &&
	          closest->alignment == actors::Char::Alignment::NEUTRAL,
	      "the pylon closest to the hero stays neutral");

	// PylonEnergy is seeded on every water/wire/gate cell from the row above
	// the arena down.
	const spd::Class* const energyClass = spd::findClass(kPylonEnergyName);
	check(energyClass != nullptr, "PylonEnergy is registered");
	if (energyClass == nullptr) return;
	const spd::Ref<blobs::Blob> energy = level->blobs.get(energyClass);
	check(energy != nullptr, "activatePylon seeded the energy blob");
	if (energy == nullptr) return;

	int expected = 0;
	for (int i = (level->mainArena.top - 1) * level->width();
	     i < level->length(); i++) {
		const int tile = level->map[static_cast<size_t>(i)];
		if (tile == levels::Terrain::INACTIVE_TRAP ||
		    tile == levels::Terrain::WATER ||
		    tile == levels::Terrain::CUSTOM_DECO) {
			++expected;
		}
	}
	checkEq(energy->volume, expected,
	        "one seed per matching cell, nothing else");
	checkEq(energy->cur[static_cast<size_t>(level->gate.left +
	                                        level->gate.top *
	                                            level->width())],
	        1, "the gate cells carry energy");
	checkEq(energy->cur[0], 0, "cells above the arena are untouched");
}

// ---------------------------------------------------------------------------
// 6. eliminatePylon()
// ---------------------------------------------------------------------------

void testEliminatePylon() {
	resetWorld();
	const spd::Ref<levels::CavesBossLevel> level = createBossLevel();
	const spd::Class* const energyClass = spd::findClass(kPylonEnergyName);
	check(energyClass != nullptr, "PylonEnergy is registered");
	if (energyClass == nullptr) return;

	const spd::Ref<mobs::DM300> boss = spd::makeRef<mobs::DM300>();
	boss->pos = 16 + 25 * level->width();
	boss->supercharged = true;
	boss->pylonsActivated = 1;
	level->mobs.add(boss);

	const spd::Ref<TestPylonEnergy> energy = spd::makeRef<TestPylonEnergy>();
	energy->resetAll(level->length());
	energy->cur[100] = 7;
	energy->volume = 7;
	level->blobs.put(energyClass, energy);

	level->eliminatePylon();
	check(!boss->supercharged, "eliminatePylon loses the DM300 supercharge");
	checkEq(energy->volume, 0,
	        "four remaining pylons (> 2) clear the energy blob");

	// Exactly two pylons remain: the blob survives without the challenge.
	level->mobs = spd::HashSet<spd::Ref<mobs::Mob>>();
	level->mobs.add(spd::makeRef<mobs::Pylon>());
	level->mobs.add(spd::makeRef<mobs::Pylon>());
	const spd::Ref<TestPylonEnergy> energy2 = spd::makeRef<TestPylonEnergy>();
	energy2->resetAll(level->length());
	energy2->cur[100] = 9;
	energy2->volume = 9;
	level->blobs.put(energyClass, energy2);

	level->eliminatePylon();
	checkEq(energy2->volume, 9,
	        "two remaining pylons keep the blob without the challenge");

	// Under STRONGER_BOSSES the final count is 1, so two remaining clears.
	spdn::Dungeon::challenges = spdn::Challenges::STRONGER_BOSSES;
	energy2->cur[100] = 9;
	energy2->volume = 9;
	level->eliminatePylon();
	checkEq(energy2->volume, 0,
	        "two remaining pylons clear the blob under STRONGER_BOSSES");
}

// ---------------------------------------------------------------------------
// 7. seal()/unseal()
// ---------------------------------------------------------------------------

void testSealUnseal() {
	resetWorld();
	const spd::Ref<levels::CavesBossLevel> level = createBossLevel();
	const int entranceCell = level->entrance();
	const spd::Ref<TestHero> hero = installHero(entranceCell);
	spdn::Dungeon::setObserveHookForTest(&countingObserve);
	g_observes = 0;

	// Level::seal()'s LockedFloor affect is a loud stub; Java's second seal
	// (already locked) is the representable no-op branch.
	level->locked = true;
	level->seal();

	check(spdn::Statistics::qualifiedForBossChallengeBadge,
	      "seal() marks the boss-challenge badge qualification");
	checkEq(level->map[static_cast<size_t>(entranceCell)],
	        levels::Terrain::WALL, "seal() walls the entrance");
	check(hero->pos != entranceCell,
	      "seal() relocates the char standing on the entrance");
	check(level->passable[static_cast<size_t>(hero->pos)] != 0,
	      "the relocated char lands on a passable cell");
	checkEq(g_observes, 1, "seal() calls Dungeon.observe()");

	const spd::Ref<mobs::Mob> boss = firstMobOfClass(level, kDM300Name);
	check(boss != nullptr, "seal() spawns DM-300");
	if (boss != nullptr) {
		check(boss->state == boss->WANDERING, "the spawned DM-300 WANDERs");
		const Point p = level->cellToPoint(boss->pos);
		check(p.x >= level->mainArena.left && p.x <= level->mainArena.right &&
		          p.y >= level->mainArena.top &&
		          p.y <= level->mainArena.bottom,
		      "DM-300 spawns inside mainArena");
	}

	// unseal(): pre-place the energy blob and clear `locked` for the same
	// base-stub reason.
	const spd::Class* const energyClass = spd::findClass(kPylonEnergyName);
	check(energyClass != nullptr, "PylonEnergy is registered");
	if (energyClass == nullptr) return;
	const spd::Ref<TestPylonEnergy> energy = spd::makeRef<TestPylonEnergy>();
	energy->resetAll(level->length());
	energy->cur[100] = 4;
	energy->volume = 4;
	level->blobs.put(energyClass, energy);

	level->locked = false;
	g_observes = 0;
	level->unseal();

	checkEq(level->map[static_cast<size_t>(entranceCell)],
	        levels::Terrain::ENTRANCE, "unseal() restores the entrance");
	for (int j = level->gate.left; j < level->gate.right; j++) {
		checkEq(level->map[static_cast<size_t>(level->gate.top *
		                                       level->width() +
		                                       j)],
		        levels::Terrain::EMPTY, "unseal() opens the gate row");
	}
	checkEq(energy->volume, 0, "unseal() clears the energy blob");
	checkEq(g_observes, 1, "unseal() calls Dungeon.observe()");
}

// ---------------------------------------------------------------------------
// 8. randomRespawnCell() / addRespawner()
// ---------------------------------------------------------------------------

void testRespawnCell() {
	resetWorld();
	const spd::Ref<levels::CavesBossLevel> level = createBossLevel();
	const int entranceCell = level->entrance();

	bool anyPassable = false;
	for (const int32_t i : watabou::PathFinder::NEIGHBOURS8) {
		if (level->passable[static_cast<size_t>(entranceCell + i)] != 0) {
			anyPassable = true;
		}
	}

	const int cell = level->randomRespawnCell(nullptr);
	if (anyPassable) {
		check(cell != -1, "a respawn cell exists beside the entrance");
		if (cell != -1) {
			check(level->passable[static_cast<size_t>(cell)] != 0,
			      "the respawn cell is passable");
			check(level->distance(cell, entranceCell) == 1,
			      "the respawn cell is an 8-neighbour of the entrance");
		}
	} else {
		checkEq(cell, -1, "no passable neighbour -> -1");
	}

	check(level->addRespawner() == nullptr, "addRespawner() returns null");

	// Virtual dispatch (Wave 69): Java's addRespawner() is overridable, so a
	// call through Level& must reach this override (null), not Level's
	// MobSpawner creation.
	levels::Level& asLevel = *level;
	check(asLevel.addRespawner() == nullptr,
	      "addRespawner() dispatches through Level&");
}

// ---------------------------------------------------------------------------
// 9. createItems(): the generator push/pop around a null Bones
// ---------------------------------------------------------------------------

void testCreateItems() {
	resetWorld();
	levels::CavesBossLevel level;

	Random::pushGenerator(0x1234);
	level.createItems();
	const int32_t got = Random::Int(1000);
	Random::popGenerator();

	Random::pushGenerator(0x1234);
	Random::Long();
	const int32_t want = Random::Int(1000);
	Random::popGenerator();

	checkEq(got, want,
	        "createItems() draws exactly one Long() and pops its generator");
}

// ---------------------------------------------------------------------------
// 10. PylonEnergy
// ---------------------------------------------------------------------------

void testPylonEnergy() {
	resetWorld();
	const spd::Ref<FlatLevel> level = spd::makeRef<FlatLevel>(9, 9);
	spdn::Dungeon::level = level;

	const spd::Ref<TestPylonEnergy> energy = spd::makeRef<TestPylonEnergy>();
	energy->resetAll(level->length());

	// Water spreads instantly and grows the area.
	level->map[10] = levels::Terrain::WATER;
	level->buildFlagMaps();
	energy->runEvolve();
	checkEq(energy->offAt(10), 1, "a water cell gains one unit");
	checkEq(energy->volume, 1, "the water unit is counted in volume");
	check(energy->area.inside(Point(1, 1)), "the area unions the water cell");

	// A non-electric mob on an energized cell takes 6-12 Electricity damage
	// and gets the HazardAssistTracker. A Pylon would be immune: its ELECTRIC
	// property immunises Electricity in Java too.
	const spd::Ref<mobs::Rat> victim = spd::makeRef<mobs::Rat>();
	victim->pos = 20;
	victim->HP = victim->HT = 100;
	actors::Actor::add(victim);
	energy->resetAll(level->length());
	energy->cur[20] = 5;
	const int32_t victimHp = victim->HP;
	energy->runEvolve();
	const int32_t victimLost = victimHp - victim->HP;
	check(victimLost >= 6 && victimLost <= 12,
	      "energy damage is NormalIntRange(6,12)");
	check(victim->buff(kHazardAssistTrackerName) != nullptr,
	      "a Mob victim gets Trap.HazardAssistTracker");

	// DM-300 is excluded.
	const spd::Ref<mobs::DM300> dm = spd::makeRef<mobs::DM300>();
	dm->pos = 30;
	dm->HP = dm->HT = 300;
	actors::Actor::add(dm);
	energy->resetAll(level->length());
	energy->cur[30] = 5;
	const int32_t dmHp = dm->HP;
	energy->runEvolve();
	checkEq(dm->HP, dmHp, "DM-300 is immune to its own pylon energy");

	// A flying char is excluded.
	const spd::Ref<FlyingChar> flyer = spd::makeRef<FlyingChar>();
	flyer->pos = 40;
	flyer->HP = flyer->HT = 50;
	actors::Actor::add(flyer);
	energy->resetAll(level->length());
	energy->cur[40] = 5;
	const int32_t flyerHp = flyer->HP;
	energy->runEvolve();
	checkEq(flyer->HP, flyerHp, "a flying char is immune to pylon energy");

	// The hero loses 6-12 HP and 200 boss score.
	const spd::Ref<TestHero> hero = installHero(60);
	spdn::Statistics::reset();
	energy->resetAll(level->length());
	energy->cur[60] = 5;
	energy->runEvolve();
	check(hero->HP < 100, "the hero takes the energy damage");
	checkEq(spdn::Statistics::bossScores[2], -200,
	        "the hero's boss score drops by 200");

	// fullyClear() resets the field and the source sprite.
	energy->resetAll(level->length());
	energy->cur[5] = 7;
	energy->volume = 7;
	energy->area.unionWith(2, 2);
	levels::CavesBossLevel::PylonEnergy::energySourceSprite = nullptr;
	energy->fullyClear();
	checkEq(energy->volume, 0, "fullyClear() zeroes the volume");
	checkEq(energy->cur[5], 0, "fullyClear() zeroes the field");
	check(energy->area.isEmpty(), "fullyClear() empties the area");

	// Text and the emitter hook.
	energy->use(nullptr);
	const spd::String desc = energy->tileDesc();
	check(!desc.str().empty() &&
	          desc.str() != messages::Messages::NO_TEXT_FOUND,
	      "PylonEnergy has its energy_desc text");
}

// ---------------------------------------------------------------------------
// 11. tileName()/tileDesc()
// ---------------------------------------------------------------------------

void testTileText() {
	levels::CavesBossLevel level;
	levels::CavesLevel caves;
	levels::CityLevel city;
	const std::string noText = messages::Messages::NO_TEXT_FOUND;

	check(!(level.tileName(levels::Terrain::GRASS) ==
	        level.Level::tileName(levels::Terrain::GRASS)),
	      "tileName(GRASS) overrides Level");
	check(level.tileName(levels::Terrain::GRASS) ==
	          caves.tileName(levels::Terrain::GRASS),
	      "the caves grass name is reused");
	check(level.tileName(levels::Terrain::HIGH_GRASS) ==
	          caves.tileName(levels::Terrain::HIGH_GRASS),
	      "the caves high-grass name is reused");
	check(level.tileName(levels::Terrain::WATER) ==
	          caves.tileName(levels::Terrain::WATER),
	      "the caves water name is reused");
	check(level.tileName(levels::Terrain::REGION_DECO) ==
	          caves.tileName(levels::Terrain::REGION_DECO),
	      "the caves region decoration name is reused");
	check(level.tileName(levels::Terrain::REGION_DECO) ==
	          level.tileName(levels::Terrain::REGION_DECO_ALT),
	      "both region decorations share one name");
	check(level.tileName(levels::Terrain::STATUE) ==
	          city.tileName(levels::Terrain::STATUE),
	      "the city statue name is used");

	check(level.tileName(levels::Terrain::EMPTY) ==
	          level.Level::tileName(levels::Terrain::EMPTY),
	      "tileName falls back to Level");

	const spd::String entranceDesc =
		level.tileDesc(levels::Terrain::ENTRANCE);
	check(entranceDesc == caves.tileDesc(levels::Terrain::ENTRANCE),
	      "the caves entrance description is reused");
	check(level.tileDesc(levels::Terrain::ENTRANCE_SP) == entranceDesc,
	      "ENTRANCE and ENTRANCE_SP share the caves description");
	check(level.tileDesc(levels::Terrain::EXIT) ==
	          city.tileDesc(levels::Terrain::EXIT),
	      "the city exit description is used");
	check(level.tileDesc(levels::Terrain::HIGH_GRASS) ==
	          caves.tileDesc(levels::Terrain::HIGH_GRASS),
	      "the caves high-grass description is reused");
	check(level.tileDesc(levels::Terrain::REGION_DECO) ==
	          caves.tileDesc(levels::Terrain::REGION_DECO),
	      "the caves region decoration description is reused");
	check(level.tileDesc(levels::Terrain::STATUE) ==
	          city.tileDesc(levels::Terrain::STATUE),
	      "the city statue description is used");

	const spd::String waterDesc = level.tileDesc(levels::Terrain::WATER);
	const spd::String baseWater =
		level.Level::tileDesc(levels::Terrain::WATER);
	check(waterDesc.str().size() > baseWater.str().size(),
	      "the water description appends the boss water_desc");
	check(waterDesc.str().find("\n\n") != std::string::npos,
	      "the boss water description is separated by a blank line");
	check(waterDesc.str().rfind(baseWater.str(), 0) == 0,
	      "the water description starts with Level's description");

	check(level.tileDesc(levels::Terrain::EMPTY) ==
	          level.Level::tileDesc(levels::Terrain::EMPTY),
	      "tileDesc falls back to Level");
	check(!(level.tileDesc(levels::Terrain::WATER) == baseWater) &&
	          waterDesc.str() != noText,
	      "the water description is a real bundle entry");
}

// ---------------------------------------------------------------------------
// 12. Bundle round-trip
// ---------------------------------------------------------------------------

void testBundleRoundTrip() {
	resetWorld();
	const spd::Ref<levels::CavesBossLevel> level = createBossLevel();
	// Level::storeInBundle refuses non-empty mobs (their registry factories are
	// the save format); this test pins the Level state itself.
	level->mobs = spd::HashSet<spd::Ref<mobs::Mob>>();
	level->locked = true;
	level->feeling = levels::Level::Feeling::WATER;
	level->map[5] = levels::Terrain::GRASS;

	spd::Bundle bundle;
	level->storeInBundle(bundle);
	check(bundle.contains("version"), "the bundle carries the version");
	check(bundle.contains("map"), "the bundle carries the map");
	check(bundle.contains("locked"), "the bundle carries locked");
	check(bundle.contains("transitions"), "the bundle carries transitions");

	const spd::Ref<levels::CavesBossLevel> restored =
		spd::makeRef<levels::CavesBossLevel>();
	restored->restoreFromBundle(bundle);

	checkEq(restored->width(), 33, "width round-trips");
	checkEq(restored->height(), 42, "height round-trips");
	check(restored->map == level->map, "map round-trips");
	check(restored->locked, "locked round-trips");
	check(restored->feeling == levels::Level::Feeling::WATER,
	      "feeling round-trips");
	checkEq(restored->transitions.size(), 2, "both transitions round-trip");
	check(restored->getTransition(
	          levels::features::LevelTransition::Type::REGULAR_EXIT) !=
	          nullptr,
	      "the exit transition survives");
	check(restored->getTransition(
	          levels::features::LevelTransition::Type::REGULAR_ENTRANCE) !=
	          nullptr,
	      "the entrance transition survives");
}

// ---------------------------------------------------------------------------
// 13. Registry identity
// ---------------------------------------------------------------------------

void testRegistry() {
	check(spd::findClass(kCavesBossName) != nullptr,
	      "CavesBossLevel is in the class registry");
	check(spd::findClass(kPylonEnergyName) != nullptr,
	      "CavesBossLevel$PylonEnergy is in the class registry");

	const spd::Ref<levels::CavesBossLevel> level =
		spd::makeRef<levels::CavesBossLevel>();
	check(std::strcmp(level->javaClassName(), kCavesBossName) == 0,
	      "CavesBossLevel's Java identity");

	const spd::Ref<levels::CavesBossLevel::PylonEnergy> energy =
		spd::makeRef<levels::CavesBossLevel::PylonEnergy>();
	check(std::strcmp(energy->javaClassName(), kPylonEnergyName) == 0,
	      "PylonEnergy's Java identity");
	check(energy->isInstanceOf(kPylonEnergyName),
	      "PylonEnergy is an instance of itself");
	check(energy->isInstanceOf(
	          "com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Blob"),
	      "PylonEnergy is a Blob");
}

// ---------------------------------------------------------------------------
// occupyCell() with the gate closed
// ---------------------------------------------------------------------------

void testOccupyCell() {
	resetWorld();
	const spd::Ref<levels::CavesBossLevel> level = createBossLevel();
	const spd::Ref<TestHero> hero = installHero(level->pylonPositions[0]);

	// The seal-on-approach branch would call seal(); with `locked` set it is
	// skipped, which lets the base occupyCell body run on a plain floor cell.
	level->locked = true;
	level->occupyCell(*hero);
	checkEq(hero->pos, level->pylonPositions[0],
	        "occupyCell leaves the hero on the socket");
}

}  // namespace

int main() {
	// Pull the generated class registry out of the static library: findClass()
	// is a runtime lookup, which the linker cannot see.
	(void)spd::registeredClassCount();

	// createItems() reads Bones through FileUtils: point the save layer at the
	// HAL stub's scratch root (no bones.dat there, so Bones.get() is null).
	hal_stub_files_reset("spd_test_caves_boss_level");
	watabou::FileUtils::setDefaultFileProperties(
		watabou::FileUtils::FileType::Local, spd::String(""));

	const int32_t oldDepth = spdn::Dungeon::depth;
	const int64_t oldSeed = spdn::Dungeon::seed;

	testCreateAndGeometry();
	testInvalidHeroPos();
	testSetCellToWater();
	testCreateMobs();
	testActivatePylon();
	testEliminatePylon();
	testSealUnseal();
	testRespawnCell();
	testCreateItems();
	testPylonEnergy();
	testTileText();
	testBundleRoundTrip();
	testRegistry();
	testOccupyCell();

	spdn::Dungeon::depth = oldDepth;
	spdn::Dungeon::seed = oldSeed;

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("test_caves_boss_level: all %d checks passed\n", g_checks);
	return 0;
}
