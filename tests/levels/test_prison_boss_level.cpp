// Unit tests for
// com.shatteredpixel.shatteredpixeldungeon.levels.PrisonBLevel -- the second
// region boss floor and the Tengu fight (PrisonBossLevel.java v4.0.3, 990
// lines).
//
// WHAT THIS PINS
//  1. The static geometry (:166-177, :223, :242, :260-261) and the
//     constructor colours / viewDistance = 12 (:73-79).
//  2. build()/create(): the 32x32 map, the entrance cell and both transitions
//     (the exit's rect is widened by (+2,+3) after construction), the locked
//     Tengu door, the hallway doors, the seven torches, the room floors and the
//     cage decoration invariant (cages only in the four start cells, at most
//     five). Same seed -> identical map.
//  3. seal()/unseal(): `locked` and the hero's LockedFloor buff, both idempotent.
//  4. The full progress() chain START -> FIGHT_START -> FIGHT_PAUSE ->
//     FIGHT_ARENA -> WON: the seal, the Tengu spawn/removal/respawn, the map
//     rebuild, the hero relocation, the boss score, the exit maze and the
//     unseal.
//  5. createMobs()/addRespawner()/randomRespawnCell(), including the -1 branch.
//  6. randomTenguCellPos() stays inside Tengu's cell.
//  7. cleanTenguCell() and placeTrapsInTenguCell(): every trap is a hidden
//     TenguDartTrap on a SECRET_TRAP tile, and PathFinder's map size is
//     restored.
//  8. tileName()/tileDesc(): the PrisonLevel bundle where Java overrides, the
//     Level fallback otherwise.
//  9. Bundle round-trips: a START level with a stored Bomb and a non-default
//     `triggered` array, and a FIGHT_PAUSE level whose Tengu lives in the
//     bundle (not in mobs).
//
// FATAL PATHS (documented, not run in-process): a non-empty heap over the
// locked Tengu door, a stored item that would be dropped into the arena, and a
// HeavyBoomerang$CircleBack buff all refuse loudly (no such state can be built
// in this port). Tengu's own damage() seam refuses to read a real
// PrisonBossLevel state (Tengu.cpp is frozen this wave), so the state machine
// is driven through the level directly.
//
// No gtest: plain checks and a nonzero exit.

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_string.h"
#include "compat/java_list.h"

#include "hal_stub.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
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
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Tengu.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bombs/Bomb.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/PrisonBossLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/LevelTransition.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/TenguDartTrap.h"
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

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace levels = spdn::levels;
namespace actors = spdn::actors;
namespace mobs = actors::mobs;
namespace hero_ns = actors::hero;
namespace traps = levels::traps;
namespace items = spdn::items;
namespace messages = spdn::messages;
namespace watabou = spd::game::com::watabou::utils;

using watabou::Point;
using watabou::Random;
using watabou::Rect;

constexpr const char* kTenguName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Tengu";
constexpr const char* kLockedFloorName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.LockedFloor";
constexpr const char* kBombName =
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.Bomb";
constexpr const char* kIronKeyName =
	"com.shatteredpixel.shatteredpixeldungeon.items.keys.IronKey";
constexpr const char* kTenguBombItemName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Tengu$BombAbility$"
	"BombItem";
constexpr const char* kTenguShockerItemName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Tengu$ShockerAbility$"
	"ShockerItem";
constexpr const char* kTenguDartTrapName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.TenguDartTrap";

using State = levels::PrisonBossLevel::State;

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
// Fixtures.
// ---------------------------------------------------------------------------

class TestHeroChar : public actors::Char {
public:
	const char* javaClassName() const override {
		return "com.testlevels.PrisonBossTestHero";
	}
	bool act() override { return false; }
};

TestHeroChar* g_hero = nullptr;
actors::Char* heroProvider() { return g_hero; }

int g_observes = 0;
void countingObserve() { ++g_observes; }

// Mob::lootChance() refuses whenever a hero exists; this probe's zero chance
// keeps Mob::die's loot roll representable (the Tengu suite's LootStub).
class LootlessTengu : public mobs::Tengu {
public:
	float lootChance() override { return 0.0f; }
};

void resetWorld() {
	actors::Actor::clear();
	spdn::Dungeon::level = nullptr;
	spdn::Dungeon::hero = nullptr;
	spdn::Dungeon::setHeroCharProvider(nullptr);
	spdn::Dungeon::setObserveHookForTest(nullptr);
	g_hero = nullptr;
	mobs::Mob::clearHeldAllies();
	spdn::Dungeon::challenges = 0;
	spdn::Dungeon::depth = 10;  // a boss depth: create() skips the item prelude
	spdn::Dungeon::branch = 0;
	spdn::Dungeon::seed = 0x5EEDF00DLL;
	spdn::Statistics::reset();
	spd::Bundle emptyBadges;
	spdn::Badges::loadGlobal(emptyBadges);
	spdn::Badges::reset();
	Random::resetGenerators();
	g_observes = 0;
}

// Builds through create() (build + flag maps + createMobs + createItems) on a
// seeded generator and owns the level.
spd::Ref<levels::PrisonBossLevel> createLevel(int64_t seed) {
	const spd::Ref<levels::PrisonBossLevel> level =
		spd::makeRef<levels::PrisonBossLevel>();
	spdn::Dungeon::level = level;
	Random::pushGenerator(seed);
	level->create();
	Random::popGenerator();
	return level;
}

spd::Ref<TestHeroChar> installFakeHero(int pos) {
	const spd::Ref<TestHeroChar> hero = spd::makeRef<TestHeroChar>();
	hero->pos = pos;
	hero->HP = 100;
	hero->HT = 100;
	g_hero = hero.get();
	spdn::Dungeon::setHeroCharProvider(&heroProvider);
	return hero;
}

// ---------------------------------------------------------------------------
// 1. Static geometry and level properties.
// ---------------------------------------------------------------------------

void testStaticGeometry() {
	resetWorld();

	checkEq(levels::PrisonBossLevel::WIDTH, 32, "WIDTH is 32");
	checkEq(levels::PrisonBossLevel::HEIGHT, 32, "HEIGHT is 32");
	checkEq(levels::PrisonBossLevel::ENTRANCE_POS, 138, "ENTRANCE_POS cell");

	const Rect& entrance = levels::PrisonBossLevel::entranceRoom;
	checkEq(entrance.left, 8, "entranceRoom left");
	checkEq(entrance.top, 2, "entranceRoom top");
	checkEq(entrance.right, 13, "entranceRoom right");
	checkEq(entrance.bottom, 8, "entranceRoom bottom");

	const Rect& hallway = levels::PrisonBossLevel::startHallway;
	checkEq(hallway.left, 9, "startHallway left");
	checkEq(hallway.top, 7, "startHallway top");
	checkEq(hallway.right, 12, "startHallway right");
	checkEq(hallway.bottom, 24, "startHallway bottom");

	const int wantCells[4][4] = {
		{5, 9, 10, 16}, {11, 9, 16, 16}, {5, 15, 10, 22}, {11, 15, 16, 22}};
	for (int i = 0; i < 4; i++) {
		const Rect& r = levels::PrisonBossLevel::startCells[i];
		checkEq(r.left, wantCells[i][0], "startCells left");
		checkEq(r.top, wantCells[i][1], "startCells top");
		checkEq(r.right, wantCells[i][2], "startCells right");
		checkEq(r.bottom, wantCells[i][3], "startCells bottom");
	}

	const Rect& tenguCell = levels::PrisonBossLevel::tenguCell;
	checkEq(tenguCell.left, 6, "tenguCell left");
	checkEq(tenguCell.top, 23, "tenguCell top");
	checkEq(tenguCell.right, 15, "tenguCell right");
	checkEq(tenguCell.bottom, 32, "tenguCell bottom");

	checkEq(levels::PrisonBossLevel::tenguCellCenter.x, 10,
	        "tenguCellCenter x");
	checkEq(levels::PrisonBossLevel::tenguCellCenter.y, 27,
	        "tenguCellCenter y");
	checkEq(levels::PrisonBossLevel::tenguCellDoor.x, 10, "tenguCellDoor x");
	checkEq(levels::PrisonBossLevel::tenguCellDoor.y, 23, "tenguCellDoor y");

	const Rect& safe = levels::PrisonBossLevel::pauseSafeArea;
	checkEq(safe.left, 9, "pauseSafeArea left");
	checkEq(safe.top, 2, "pauseSafeArea top");
	checkEq(safe.right, 12, "pauseSafeArea right");
	checkEq(safe.bottom, 12, "pauseSafeArea bottom");

	const Rect& arena = levels::PrisonBossLevel::arena;
	checkEq(arena.left, 3, "arena left");
	checkEq(arena.top, 1, "arena top");
	checkEq(arena.right, 18, "arena right");
	checkEq(arena.bottom, 16, "arena bottom");

	checkEq(levels::PrisonBossLevel::endStart.x, 11, "endStart x");
	checkEq(levels::PrisonBossLevel::endStart.y, 9, "endStart y");
	checkEq(levels::PrisonBossLevel::levelExit.x, 22, "levelExit x");
	checkEq(levels::PrisonBossLevel::levelExit.y, 15, "levelExit y");

	levels::PrisonBossLevel level;
	checkEq(level.color1, 0x6a723d, "color1");
	checkEq(level.color2, 0x88924c, "color2");
	checkEq(level.viewDistance, 12, "viewDistance is 12");
	checkEq(static_cast<long long>(level.state()),
	        static_cast<long long>(State::START), "a fresh level is START");
	check(std::strcmp(level.tilesTex(), Assets::Environment::TILES_PRISON) == 0, "tilesTex matches Java");
	check(std::strcmp(level.waterTex(), Assets::Environment::WATER_PRISON) == 0, "waterTex matches Java");
	checkEq(static_cast<long long>(level.triggered.size()), 4,
	        "triggered starts as Java's boolean[4]");
}

// ---------------------------------------------------------------------------
// 2. build()/create() geometry.
// ---------------------------------------------------------------------------

void testBuildStart() {
	resetWorld();

	const spd::Ref<levels::PrisonBossLevel> level = createLevel(0x5EED);
	const int w = level->width();

	checkEq(level->width(), 32, "built width");
	checkEq(level->height(), 32, "built height");
	checkEq(level->length(), 1024, "built length");
	checkEq(static_cast<long long>(level->state()),
	        static_cast<long long>(State::START), "build leaves START");

	checkEq(level->entrance(), levels::PrisonBossLevel::ENTRANCE_POS,
	        "entrance cell");
	checkEq(level->map[static_cast<size_t>(level->entrance())],
	        levels::Terrain::ENTRANCE, "entrance tile");

	// Two transitions: entrance at ENTRANCE_POS, exit at levelExit widened by
	// (+2,+3) after construction.
	checkEq(level->transitions.size(), 2, "two transitions");
	bool sawEntrance = false;
	bool sawExit = false;
	for (const spd::Ref<levels::features::LevelTransition>& t :
	     level->transitions) {
		if (t->type == levels::features::LevelTransition::Type::
		                      REGULAR_ENTRANCE) {
			sawEntrance = true;
			checkEq(t->cell(), levels::PrisonBossLevel::ENTRANCE_POS,
			        "entrance transition cell");
		} else if (t->type == levels::features::LevelTransition::Type::
		                           REGULAR_EXIT) {
			sawExit = true;
			const int exitCell =
				levels::PrisonBossLevel::levelExit.x +
				levels::PrisonBossLevel::levelExit.y * w;
			checkEq(t->cell(), exitCell, "exit transition cell");
			checkEq(t->left, 22, "exit transition left");
			checkEq(t->top, 15, "exit transition top");
			checkEq(t->right, 24, "exit right is +2");
			checkEq(t->bottom, 18, "exit bottom is +3");
			checkEq(t->width(), 3, "exit width is right-left+1");
			checkEq(t->height(), 4, "exit height is bottom-top+1");
		} else {
			check(false, "only regular entrance/exit transitions");
		}
	}
	check(sawEntrance, "the entrance transition exists");
	check(sawExit, "the exit transition exists");

	checkEq(level->map[static_cast<size_t>(10 + 23 * w)],
	        levels::Terrain::LOCKED_DOOR, "Tengu's door starts locked");
	checkEq(level->map[static_cast<size_t>(10 + 7 * w)],
	        levels::Terrain::DOOR, "hallway top door");
	checkEq(level->map[static_cast<size_t>(9 + 12 * w)],
	        levels::Terrain::DOOR, "hallway left door 1");
	checkEq(level->map[static_cast<size_t>(11 + 12 * w)],
	        levels::Terrain::DOOR, "hallway right door 1");
	checkEq(level->map[static_cast<size_t>(9 + 18 * w)],
	        levels::Terrain::DOOR, "hallway left door 2");
	checkEq(level->map[static_cast<size_t>(11 + 18 * w)],
	        levels::Terrain::DOOR, "hallway right door 2");

	const Point torches[7] = {Point(10, 2),  Point(7, 9),  Point(13, 9),
	                          Point(7, 15), Point(13, 15), Point(8, 23),
	                          Point(12, 23)};
	for (const Point& p : torches) {
		checkEq(level->map[static_cast<size_t>(p.x + p.y * w)],
		        levels::Terrain::WALL_DECO, "torch tile");
	}

	// Entrance room interior (margin 1) and hallway are floor.
	checkEq(level->map[static_cast<size_t>(9 + 3 * w)], levels::Terrain::EMPTY,
	        "entrance room floor");
	checkEq(level->map[static_cast<size_t>(11 + 6 * w)],
	        levels::Terrain::EMPTY, "entrance room floor 2");
	checkEq(level->map[static_cast<size_t>(10 + 8 * w)],
	        levels::Terrain::EMPTY, "hallway floor");

	// Tengu's cell interior is floor, its border wall.
	checkEq(level->map[static_cast<size_t>(7 + 24 * w)],
	        levels::Terrain::EMPTY, "tengu cell floor");
	checkEq(level->map[static_cast<size_t>(13 + 30 * w)],
	        levels::Terrain::EMPTY, "tengu cell floor 2");
	checkEq(level->map[static_cast<size_t>(6 + 23 * w)],
	        levels::Terrain::WALL, "tengu cell corner wall");

	// Cages: at most 5 REGION_DECO cells, all inside the four start cells.
	int cages = 0;
	for (int y = 0; y < level->height(); y++) {
		for (int x = 0; x < w; x++) {
			if (level->map[static_cast<size_t>(x + y * w)] !=
			    levels::Terrain::REGION_DECO) {
				continue;
			}
			cages++;
			bool insideStartCell = false;
			for (const Rect& r : levels::PrisonBossLevel::startCells) {
				if (x >= r.left + 1 && x <= r.right - 2 && y >= r.top + 1 &&
				    y <= r.bottom - 2) {
					insideStartCell = true;
				}
			}
			check(insideStartCell, "a cage is inside a start cell");
		}
	}
	check(cages <= 5, "at most five cages");

	// createMobs() created the tracked Tengu; addRespawner() is null.
	check(level->tengu != nullptr, "createMobs creates Tengu");
	if (level->tengu != nullptr) {
		check(std::strcmp(level->tengu->javaClassName(), kTenguName) == 0,
		      "the tracked mob is a Tengu");
	}
	check(level->addRespawner() == nullptr, "addRespawner is null");
}

void testBuildDeterminism() {
	resetWorld();

	const spd::Ref<levels::PrisonBossLevel> a = createLevel(0x5EED);
	const spd::Ref<levels::PrisonBossLevel> b = createLevel(0x5EED);
	check(a->map == b->map, "same seed -> identical map");
}

// ---------------------------------------------------------------------------
// 3. seal()/unseal().
// ---------------------------------------------------------------------------

void testSealUnseal() {
	resetWorld();
	spdn::Dungeon::setObserveHookForTest(&countingObserve);

	const spd::Ref<levels::PrisonBossLevel> level = createLevel(0x5EED);
	const spd::Ref<TestHeroChar> hero = installFakeHero(10 + 5 * 32);

	const bool oldBadge = spdn::Statistics::qualifiedForBossChallengeBadge;

	level->seal();
	check(level->locked, "seal locks the level");
	check(hero->buff(kLockedFloorName) != nullptr,
	      "seal attaches LockedFloor to the hero");

	const int buffsAfterSeal = hero->buffs().size();
	level->seal();
	checkEq(hero->buffs().size(), buffsAfterSeal,
	        "a second seal is a no-op");

	level->unseal();
	check(!level->locked, "unseal unlocks the level");
	check(hero->buff(kLockedFloorName) == nullptr,
	      "unseal detaches LockedFloor");
	level->unseal();
	check(!level->locked, "a second unseal is a no-op");

	spdn::Statistics::qualifiedForBossChallengeBadge = oldBadge;
}

// ---------------------------------------------------------------------------
// 4. The full progress() chain.
// ---------------------------------------------------------------------------

void testProgressToWon() {
	resetWorld();
	spdn::Dungeon::setObserveHookForTest(&countingObserve);

	const spd::Ref<levels::PrisonBossLevel> level = createLevel(0x5EED);
	const int w = level->width();
	const spd::Ref<TestHeroChar> hero = installFakeHero(10 + 5 * 32);

	const bool oldBadge = spdn::Statistics::qualifiedForBossChallengeBadge;
	spdn::Statistics::qualifiedForBossChallengeBadge = false;

	// START -> FIGHT_START
	level->progress();
	checkEq(static_cast<long long>(level->state()),
	        static_cast<long long>(State::FIGHT_START),
	        "START progresses to FIGHT_START");
	check(level->locked, "the fight seals the level");
	check(hero->buff(kLockedFloorName) != nullptr,
	      "the fight attaches LockedFloor");
	check(spdn::Statistics::qualifiedForBossChallengeBadge,
	      "the fight sets the boss-challenge badge flag");
	checkEq(level->map[static_cast<size_t>(10 + 23 * w)],
	        levels::Terrain::LOCKED_DOOR, "the Tengu door locks");
	check(level->tengu != nullptr, "Tengu exists");
	if (level->tengu != nullptr) {
		checkEq(level->tengu->pos, 10 + 27 * w, "Tengu starts at cell centre");
		check(level->tengu->state == level->tengu->HUNTING,
		      "Tengu starts HUNTING");
	}
	check(level->mobs.contains(level->tengu), "Tengu joins the level mobs");

	// FIGHT_START -> FIGHT_PAUSE
	level->progress();
	checkEq(static_cast<long long>(level->state()),
	        static_cast<long long>(State::FIGHT_PAUSE),
	        "FIGHT_START progresses to FIGHT_PAUSE");
	check(!level->mobs.contains(level->tengu),
	      "Tengu leaves the level mobs while paused");
	checkEq(level->map[static_cast<size_t>(10 + 23 * w)],
	        levels::Terrain::DOOR, "the Tengu door opens in the pause");
	checkEq(level->transitions.size(), 0, "the pause has no transitions");

	// FIGHT_PAUSE -> FIGHT_ARENA
	level->progress();
	checkEq(static_cast<long long>(level->state()),
	        static_cast<long long>(State::FIGHT_ARENA),
	        "FIGHT_PAUSE progresses to FIGHT_ARENA");
	checkEq(level->tengu->pos, (3 + 15 / 2) + w * (1 + 2),
	        "Tengu is placed in the arena");
	check(level->mobs.contains(level->tengu), "Tengu rejoins the mobs");
	checkEq(level->map[static_cast<size_t>(10 + 8 * w)],
	        levels::Terrain::EMPTY, "the arena ellipse is open in the middle");
	checkEq(level->map[0], levels::Terrain::WALL,
	        "the arena map is walled outside the ellipse");

	// FIGHT_ARENA -> WON. Mob::die's loot roll needs a hero and a zero loot
	// chance, and Tengu::die's mask drop is skipped with a non-NONE subclass:
	// the exact setup of the Tengu suite's die() test.
	const spd::Ref<LootlessTengu> lootless = spd::makeRef<LootlessTengu>();
	lootless->pos = level->tengu->pos;
	lootless->HP = level->tengu->HP;
	lootless->HT = level->tengu->HT;
	lootless->state = lootless->HUNTING;
	level->mobs.remove(level->tengu);
	actors::Actor::remove(level->tengu);
	level->tengu = lootless;
	level->mobs.add(lootless);
	actors::Actor::add(lootless);

	const spd::Ref<hero_ns::Hero> realHero = spd::makeRef<hero_ns::Hero>();
	realHero->pos = hero->pos;
	realHero->HP = 0;
	realHero->lvl = 1;
	realHero->subClass = hero_ns::HeroSubClass::ASSASSIN;
	spdn::Dungeon::hero = realHero;
	hero->HP = 0;  // a dead heroChar skips Mob::die's GLog refusal

	const int scoreBefore = spdn::Statistics::bossScores[1];
	level->progress();

	checkEq(static_cast<long long>(level->state()),
	        static_cast<long long>(State::WON),
	        "FIGHT_ARENA progresses to WON");
	checkEq(spdn::Statistics::bossScores[1], scoreBefore + 2000,
	        "defeating Tengu adds 2000 boss score");
	checkEq(hero->pos, 6 + 4 + (23 + 2) * w, "the hero is relocated");
	check(!level->locked, "the won fight unseals");
	check(hero->buff(kLockedFloorName) == nullptr,
	      "the won fight detaches LockedFloor");
	checkEq(level->map[static_cast<size_t>(10 + 23 * w)],
	        levels::Terrain::DOOR, "the Tengu door is open at the end");
	checkEq(level->transitions.size(), 2,
	        "the end map restores both transitions");
	checkEq(level->tengu->HP, 0, "Tengu is dead");
	check(g_observes > 0, "the map rebuilds observed the level");

	spdn::Statistics::qualifiedForBossChallengeBadge = oldBadge;
}

// ---------------------------------------------------------------------------
// 5. createMobs()/addRespawner()/randomRespawnCell().
// ---------------------------------------------------------------------------

void testOccupyCellTrigger() {
	resetWorld();
	spdn::Dungeon::setObserveHookForTest(&countingObserve);

	const spd::Ref<levels::PrisonBossLevel> level = createLevel(0x5EED);
	const spd::Ref<TestHeroChar> hero = installFakeHero(7 + 24 * 32);

	level->occupyCell(*hero);
	checkEq(static_cast<long long>(level->state()),
	        static_cast<long long>(State::FIGHT_START),
	        "occupyCell below Tengu's cell starts the fight");
}

void testRespawnCell() {
	resetWorld();

	const spd::Ref<levels::PrisonBossLevel> level = createLevel(0x5EED);
	const int entrance = level->entrance();

	Random::pushGenerator(0x1234);
	const int cell = level->randomRespawnCell(nullptr);
	Random::popGenerator();
	check(cell != -1, "a respawn cell is found");

	bool isNeighbour = false;
	for (const int32_t i : watabou::PathFinder::NEIGHBOURS8) {
		if (cell == entrance + i) isNeighbour = true;
	}
	check(isNeighbour, "the respawn cell is an entrance neighbour");
	if (cell >= 0) {
		check(level->passable[static_cast<size_t>(cell)] != 0,
		      "the respawn cell is passable");
	}

	for (const int32_t i : watabou::PathFinder::NEIGHBOURS8) {
		level->map[static_cast<size_t>(entrance + i)] = levels::Terrain::WALL;
	}
	level->buildFlagMaps();
	checkEq(level->randomRespawnCell(nullptr), -1,
	        "no passable neighbour -> -1");
}

// ---------------------------------------------------------------------------
// 6. randomTenguCellPos().
// ---------------------------------------------------------------------------

void testTenguCellPositions() {
	resetWorld();

	const spd::Ref<levels::PrisonBossLevel> level = createLevel(0x5EED);
	const Rect& cellRect = levels::PrisonBossLevel::tenguCell;

	Random::pushGenerator(0x1234);
	for (int n = 0; n < 50; n++) {
		const int p = level->randomTenguCellPos();
		const Point pt = level->cellToPoint(p);
		check(pt.x >= cellRect.left + 1 && pt.x <= cellRect.right - 2 &&
		          pt.y >= cellRect.top + 1 && pt.y <= cellRect.bottom - 2,
		      "randomTenguCellPos stays inside the cell");
		check(level->map[static_cast<size_t>(p)] != levels::Terrain::WALL,
		      "randomTenguCellPos never picks a cell wall");
	}
	Random::popGenerator();
}

// ---------------------------------------------------------------------------
// 7. cleanTenguCell()/placeTrapsInTenguCell().
// ---------------------------------------------------------------------------

void testTenguCellTraps() {
	resetWorld();

	const spd::Ref<levels::PrisonBossLevel> level = createLevel(0x5EED);
	const int w = level->width();
	const spd::Ref<TestHeroChar> hero = installFakeHero(9 + 26 * w);

	level->tengu->pos = 7 + 24 * w;

	// cleanTenguCell wipes the cell's traps and repaints its interior.
	level->traps.put(7 + 24 * w, spd::makeRef<traps::TenguDartTrap>());
	level->cleanTenguCell();
	check(level->traps.isEmpty(), "cleanTenguCell clears the cell's traps");
	checkEq(level->map[static_cast<size_t>(7 + 24 * w)],
	        levels::Terrain::EMPTY, "cleanTenguCell repaints the interior");
	checkEq(level->map[static_cast<size_t>(13 + 30 * w)],
	        levels::Terrain::EMPTY, "cleanTenguCell repaints the interior 2");

	// Trap patching: Tengu local (0,0), hero local (2,2): Manhattan 4, inside
	// the 0.4 fill window [3,6], so the retry loop terminates quickly.
	Random::pushGenerator(0x5EED);
	level->placeTrapsInTenguCell(0.4f);
	Random::popGenerator();

	int placed = 0;
	for (const int cell : level->traps.keyArray()) {
		const spd::Ref<traps::Trap> trap = level->traps.get(cell);
		check(trap != nullptr, "a placed trap is non-null");
		if (trap == nullptr) {
			continue;
		}
		check(trap->isInstanceOf(kTenguDartTrapName),
		      "every patch trap is a TenguDartTrap");
		check(!trap->visible, "the dart traps are hidden");
		checkEq(level->map[static_cast<size_t>(cell)],
		        levels::Terrain::SECRET_TRAP, "the trap cell is SECRET_TRAP");
		placed++;
	}
	check(placed > 0, "the patch placed at least one trap");
	checkEq(static_cast<long long>(watabou::PathFinder::distance.size()),
	        static_cast<long long>(level->length()),
	        "PathFinder's map size is restored");
}

// ---------------------------------------------------------------------------
// 8. tileName()/tileDesc().
// ---------------------------------------------------------------------------

void testTileText() {
	levels::PrisonBossLevel level;
	const std::string noText = messages::Messages::NO_TEXT_FOUND;

	const spd::String waterName = level.tileName(levels::Terrain::WATER);
	check(!waterName.str().empty() && waterName.str() != noText,
	      "tileName(WATER) finds the PrisonLevel bundle");

	const spd::String decoName = level.tileName(levels::Terrain::REGION_DECO);
	check(decoName == level.tileName(levels::Terrain::REGION_DECO_ALT),
	      "both region decorations share one name");
	check(!decoName.str().empty() && decoName.str() != noText,
	      "tileName(REGION_DECO) finds the bundle");

	check(level.tileName(levels::Terrain::EMPTY) ==
	          level.Level::tileName(levels::Terrain::EMPTY),
	      "tileName falls back to Level for other tiles");

	const spd::String emptyDecoDesc =
		level.tileDesc(levels::Terrain::EMPTY_DECO);
	check(!emptyDecoDesc.str().empty() && emptyDecoDesc.str() != noText,
	      "tileDesc(EMPTY_DECO) finds the bundle");

	const spd::String shelfDesc = level.tileDesc(levels::Terrain::BOOKSHELF);
	check(!shelfDesc.str().empty() && shelfDesc.str() != noText,
	      "tileDesc(BOOKSHELF) finds the bundle");

	const spd::String decoDesc = level.tileDesc(levels::Terrain::REGION_DECO);
	check(decoDesc == level.tileDesc(levels::Terrain::REGION_DECO_ALT),
	      "both region decorations share one description");

	check(level.tileDesc(levels::Terrain::EMPTY) ==
	          level.Level::tileDesc(levels::Terrain::EMPTY),
	      "tileDesc falls back to Level for other tiles");
}

// ---------------------------------------------------------------------------
// 9. Bundle round-trips.
// ---------------------------------------------------------------------------

void testBundleRoundTripStart() {
	resetWorld();

	const spd::Ref<levels::PrisonBossLevel> source = createLevel(0x5EED);
	source->storedItems.add(spd::makeRef<items::bombs::Bomb>());
	source->triggered = {true, false, true, false};

	spd::Bundle outer;
	outer.putBundlable("level", source.get());
	spd::Bundle levelBundle = outer.getBundle("level");

	check(levelBundle.contains("state"), "the state is saved");
	check(levelBundle.contains("tengu"), "Tengu is saved outside mobs");
	check(levelBundle.contains("storeditems"), "the stored items are saved");
	check(levelBundle.contains("triggered"), "the triggered array is saved");

	levels::PrisonBossLevel restored;
	restored.restoreFromBundle(levelBundle);

	checkEq(restored.width(), 32, "restored width");
	checkEq(restored.height(), 32, "restored height");
	check(restored.map == source->map, "restored map matches the build");
	checkEq(static_cast<long long>(restored.state()),
	        static_cast<long long>(State::START), "restored state");
	check(restored.tengu != nullptr, "restored Tengu");
	checkEq(restored.transitions.size(), 2, "restored transitions");
	checkEq(restored.storedItems.size(), 1, "restored stored item count");
	if (restored.storedItems.size() == 1) {
		check(restored.storedItems.get(0)->isInstanceOf(kBombName),
		      "the stored item restored as a Bomb");
	}
	checkEq(static_cast<long long>(restored.triggered.size()), 4,
	        "restored triggered length");
	if (restored.triggered.size() == 4) {
		check(restored.triggered[0] && !restored.triggered[1] &&
		          restored.triggered[2] && !restored.triggered[3],
		      "the triggered values round-trip");
	}

	// getItemsToPreserve... keeps the stored Bomb but filters Tengu's
	// BombItem/ShockerItem (Java's `instanceof` loop); a hero is needed for
	// the base body. The base body also harvests the level's HEAP items --
	// createItems leaves an IronKey -- so the IronKey is expected back too.
	const spd::Ref<TestHeroChar> preserveHero =
		installFakeHero(10 + 5 * 32);
	(void)preserveHero;
	source->storedItems.add(
		spd::makeRef<mobs::Tengu::BombAbility::BombItem>());
	source->storedItems.add(
		spd::makeRef<mobs::Tengu::ShockerAbility::ShockerItem>());
	const spd::ArrayList<spd::Ref<items::Item>> preserved =
		source->getItemsToPreserveFromSealedResurrect();
	int bombs = 0;
	int bombItems = 0;
	int shockerItems = 0;
	int ironKeys = 0;
	for (const spd::Ref<items::Item>& item : preserved.vec()) {
		if (item->isInstanceOf(kBombName)) ++bombs;
		if (item->isInstanceOf(kTenguBombItemName)) ++bombItems;
		if (item->isInstanceOf(kTenguShockerItemName)) ++shockerItems;
		if (item->isInstanceOf(kIronKeyName)) ++ironKeys;
	}
	checkEq(bombItems, 0, "BombItem is filtered out");
	checkEq(shockerItems, 0, "ShockerItem is filtered out");
	checkEq(bombs, 1, "the plain stored Bomb is preserved");
	checkEq(ironKeys, 1, "the level's IronKey heap is preserved");
	checkEq(preserved.size(), 2,
	        "exactly the stored Bomb and the IronKey survive");
}

void testBundleRoundTripPause() {
	resetWorld();
	spdn::Dungeon::setObserveHookForTest(&countingObserve);

	const spd::Ref<levels::PrisonBossLevel> source = createLevel(0x5EED);
	const spd::Ref<TestHeroChar> hero = installFakeHero(10 + 5 * 32);
	(void)hero;
	source->progress();  // FIGHT_START
	source->progress();  // FIGHT_PAUSE
	checkEq(static_cast<long long>(source->state()),
	        static_cast<long long>(State::FIGHT_PAUSE),
	        "the source is in FIGHT_PAUSE");

	spd::Bundle outer;
	outer.putBundlable("level", source.get());
	spd::Bundle levelBundle = outer.getBundle("level");

	levels::PrisonBossLevel restored;
	restored.restoreFromBundle(levelBundle);

	checkEq(static_cast<long long>(restored.state()),
	        static_cast<long long>(State::FIGHT_PAUSE),
	        "the pause state round-trips");
	check(restored.tengu != nullptr,
	      "the paused Tengu restores from the bundle");
	check(restored.mobs.isEmpty(), "the paused mobs set stays empty");
	checkEq(restored.transitions.size(), 0, "the pause has no transitions");
	// The pause level was sealed when the fight started (Level.seal is only
	// undone in FIGHT_ARENA), and Java's Level stores `locked` in the bundle,
	// so the restored level is still locked.
	check(restored.locked, "the sealed pause level round-trips locked");
}

}  // namespace

int main() {
	// Pull the generated class registry out of the static library: findClass()
	// is a runtime lookup, which the linker cannot see.
	(void)spd::registeredClassCount();

	// createItems() reads Bones through FileUtils: point the save layer at the
	// HAL stub's scratch root (no bones.dat there, so Bones.get() is null).
	hal_stub_files_reset("spd_test_prison_boss_level");
	watabou::FileUtils::setDefaultFileProperties(
		watabou::FileUtils::FileType::Local, spd::String(""));

	const int32_t oldDepth = spdn::Dungeon::depth;
	const int32_t oldBranch = spdn::Dungeon::branch;
	const int64_t oldSeed = spdn::Dungeon::seed;

	testStaticGeometry();
	testBuildStart();
	testBuildDeterminism();
	testSealUnseal();
	testProgressToWon();
	testOccupyCellTrigger();
	testRespawnCell();
	testTenguCellPositions();
	testTenguCellTraps();
	testTileText();
	testBundleRoundTripStart();
	testBundleRoundTripPause();

	spdn::Dungeon::depth = oldDepth;
	spdn::Dungeon::branch = oldBranch;
	spdn::Dungeon::seed = oldSeed;

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures,
		             g_checks);
		return 1;
	}
	std::printf("test_prison_boss_level: all %d checks passed\n", g_checks);
	return 0;
}
