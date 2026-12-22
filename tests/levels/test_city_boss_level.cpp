// Headless tests for CityBossLevel (extends Level) and LastShopLevel (extends
// RegularLevel) -- CityBossLevel.java v4.0.3 (833 lines) and
// LastShopLevel.java v4.0.3 (207 lines).
//
// WHAT THIS PINS
//  1. The static arena geometry (:66-86): WIDTH/HEIGHT, the arena centre
//     (no RNG draw for an odd-sized Rect), throne and the four pedestals in
//     Java's order, plus bottomDoor/topDoor.
//  2. CityBossLevel::build(): size, the entrance and exit transitions, the
//     locked top door / open bottom door, the throne carpet, pedestals,
//     statues, chasm hallway, Imp-shop pedestal/statues and the eight
//     pillars. Plus same-seed determinism.
//  3. seal()/unseal(): the hero gets LockedFloor, the boss-challenge flag is
//     set, a WANDERING DwarfKing is spawned on the throne, the bottom door
//     locks, and unseal restores both doors and detaches the buff. The seal is
//     triggered from occupyCell() for the hero below the locked top door.
//  4. The arena helpers: getSummoningPos()/getKing() agree with
//     DwarfKing::summoningPos() (the DwarfKing port reads the arena through
//     its seam, which seal() installs); three pending summonings pin the
//     fourth pedestal, four pin -1.
//  5. randomRespawnCell() for CityBossLevel (entrance neighbours) and
//     LastShopLevel (roomEntrance points), including the -1 branch.
//  6. tileName()/tileDesc() for both levels: the CityLevel bundle where Java
//     overrides, the Level fallback otherwise.
//  7. LastShopLevel's own surface: colours, textures, createMob()/addRespawner()
//     null, initRooms() returning Java's list minus the unported ImpShopRoom,
//     painter() matching a CityPainter at 0.10/4 + 0.10/3, and createItems()
//     consuming exactly one Random.Long() around the unported Bones read.
//  8. Bundle round-trips: a built CityBossLevel (map, transitions, imp_shop
//     stand-in, locked) through Bundle, and the registry resolving both Java
//     names.
//
// LastShopLevel::build() is not driven here: it runs the whole room/builder
// pipeline (covered by tests/levelgen/test_regular_level.cpp) and its only own
// additions are the CHASM feeling and the SECRET_DOOR rewrite. The properties,
// the guarded ImpShopRoom room list, the painter configuration and the
// createItems RNG contract are pinned instead.
//
// FATAL PATHS (documented, not run in-process): getSummoningPos() with no
// king throws NullPointerException (Java NPEs too); Level::seal()'s
// first-seal branch is replaced by the exact Java body in CityBossLevel, so
// the LockedFloor path is exercised here; a non-empty heap at the bottom door
// refuses loudly.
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
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/DwarfKing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/CityBossLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/LastShopLevel.h"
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
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/CityPainter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/ShopRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/entrance/EntranceRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/exit/ExitRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"
#include "game/com/watabou/utils/Rect.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace levels = spdn::levels;
namespace actors = spdn::actors;
namespace mobs = actors::mobs;
namespace painters = levels::painters;
namespace rooms = levels::rooms;
namespace features = levels::features;
namespace messages = spdn::messages;
namespace watabou = spd::game::com::watabou::utils;

using watabou::Random;

constexpr const char* kCityBossName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.CityBossLevel";
constexpr const char* kLastShopName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.LastShopLevel";
constexpr const char* kDwarfKingName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DwarfKing";
constexpr const char* kSummoningName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DwarfKing$Summoning";
constexpr const char* kDKGhoulName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DwarfKing$DKGhoul";
constexpr const char* kLockedFloorName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.LockedFloor";

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const char* what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what);
		++g_failures;
	}
}

void check(bool ok, const std::string& what) { check(ok, what.c_str()); }

void checkEq(long long got, long long want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %lld, want %lld)\n", what, got,
		             want);
		++g_failures;
	}
}

// ---------------------------------------------------------------------------
// World reset and test doubles.
// ---------------------------------------------------------------------------

class TestHeroChar : public actors::Char {
public:
	const char* javaClassName() const override {
		return "com.testlevels.CityBossTestHero";
	}
	bool act() override { return false; }
};

TestHeroChar* g_hero = nullptr;

actors::Char* heroProvider() { return g_hero; }

int g_observes = 0;

void countingObserve() { ++g_observes; }

// A plain room: fills itself with EMPTY floor and marks its doors REGULAR.
class PlainRoom : public rooms::Room {
public:
	void paint(levels::Level& level) override {
		painters::Painter::fill(level, *this, levels::Terrain::EMPTY);
		for (const spd::Ref<Door>& door : connected.values()) {
			if (door != nullptr) door->set(Door::Type::REGULAR);
		}
	}

	const char* javaClassName() const override {
		return "com.testlevels.CityBossPlainRoom";
	}
};

void resetWorld() {
	actors::Actor::clear();
	spdn::Dungeon::level = nullptr;
	spdn::Dungeon::hero = nullptr;
	spdn::Dungeon::setHeroCharProvider(nullptr);
	g_hero = nullptr;
	mobs::Mob::clearHeldAllies();
	spdn::Dungeon::challenges = 0;
	Random::resetGenerators();
	mobs::DwarfKing::clearBossArenaForTest();
	spdn::Dungeon::setObserveHookForTest(nullptr);
	g_observes = 0;
}

// Runs CityBossLevel::build() on a seeded generator and owns the level.
spd::Ref<levels::CityBossLevel> buildCityBoss(int64_t seed) {
	spd::Ref<levels::CityBossLevel> level =
		spd::makeRef<levels::CityBossLevel>();
	Random::pushGenerator(seed);
	level->build();
	Random::popGenerator();
	return level;
}

int countMobsNamed(levels::Level& level, const char* name) {
	int count = 0;
	for (const spd::Ref<mobs::Mob>& m : level.mobs) {
		if (std::strcmp(m->javaClassName(), name) == 0) ++count;
	}
	return count;
}

// ---------------------------------------------------------------------------
// 1. Static arena geometry
// ---------------------------------------------------------------------------

void testStaticArena() {
	resetWorld();

	checkEq(levels::CityBossLevel::WIDTH, 15, "WIDTH is 15");
	checkEq(levels::CityBossLevel::HEIGHT, 48, "HEIGHT is 48");
	checkEq(levels::CityBossLevel::bottomDoor, 562, "bottomDoor cell");
	checkEq(levels::CityBossLevel::topDoor, 382, "topDoor cell");

	// Java's static block calls arena.center(); the arena is 13x13, so both
	// spans are odd and Rect.center() draws nothing. Prove the no-draw with a
	// seeded probe.
	const watabou::Rect arena(levels::CityBossLevel::ARENA_LEFT,
	                          levels::CityBossLevel::ARENA_TOP,
	                          levels::CityBossLevel::ARENA_RIGHT,
	                          levels::CityBossLevel::ARENA_BOTTOM);
	checkEq(arena.width(), 13, "arena is 13 wide");
	checkEq(arena.height(), 13, "arena is 13 high");

	Random::pushGenerator(0x5EED);
	const watabou::Point c = arena.center();
	const int probe = Random::Int(1000);
	Random::popGenerator();

	Random::pushGenerator(0x5EED);
	const int wantProbe = Random::Int(1000);
	Random::popGenerator();

	check(probe == wantProbe,
	      "arena.center() consumes no RNG (odd spans)");
	checkEq(c.x, 7, "arena centre x");
	checkEq(c.y, 31, "arena centre y");

	checkEq(levels::CityBossLevel::throne, c.x + c.y * 15, "throne cell");
	checkEq(levels::CityBossLevel::throne, 472, "throne is (7,31)");

	const int wantPedestals[4] = {
		(c.x - 3) + (c.y - 3) * 15,
		(c.x + 3) + (c.y - 3) * 15,
		(c.x + 3) + (c.y + 3) * 15,
		(c.x - 3) + (c.y + 3) * 15,
	};
	for (int i = 0; i < 4; i++) {
		checkEq(levels::CityBossLevel::pedestals[i], wantPedestals[i],
		        "pedestal follows Java's static formula");
		check(arena.inside(watabou::Point(
		          levels::CityBossLevel::pedestals[i] % 15,
		          levels::CityBossLevel::pedestals[i] / 15)),
		      "pedestal is inside the arena rect");
	}
	checkEq(levels::CityBossLevel::pedestals[0], 424, "pedestal 0");
	checkEq(levels::CityBossLevel::pedestals[1], 430, "pedestal 1");
	checkEq(levels::CityBossLevel::pedestals[2], 520, "pedestal 2");
	checkEq(levels::CityBossLevel::pedestals[3], 514, "pedestal 3");
}

// ---------------------------------------------------------------------------
// 2. build() geometry
// ---------------------------------------------------------------------------

void testBuildGeometry() {
	resetWorld();
	spdn::Dungeon::depth = 20;
	spdn::Dungeon::branch = 0;

	const spd::Ref<levels::CityBossLevel> level = buildCityBoss(0x5EED);

	checkEq(level->width(), 15, "built width");
	checkEq(level->height(), 48, "built height");
	checkEq(level->length(), 720, "built length");

	// Entrance: entry room centre + (0,2), REGULAR_ENTRANCE transition.
	checkEq(level->entrance(), 667, "entrance cell");
	checkEq(level->map[667], levels::Terrain::ENTRANCE, "entrance tile");
	checkEq(level->exit(), 127, "exit cell");
	checkEq(level->map[127], levels::Terrain::EXIT, "exit tile");

	checkEq(level->transitions.size(), 2, "two transitions");
	for (const spd::Ref<features::LevelTransition>& t :
	     level->transitions) {
		if (t->type == features::LevelTransition::Type::REGULAR_ENTRANCE) {
			checkEq(t->cell(), 667, "entrance transition cell");
		} else if (t->type ==
		           features::LevelTransition::Type::REGULAR_EXIT) {
			checkEq(t->cell(), 127, "exit transition cell");
			// Java re-sets the exit rect to (4,4)-(10,8); LevelTransition's
			// width()/height() are inclusive.
			checkEq(t->left, 4, "exit transition left");
			checkEq(t->top, 4, "exit transition top");
			checkEq(t->right, 10, "exit transition right");
			checkEq(t->bottom, 8, "exit transition bottom");
			checkEq(t->width(), 7, "exit transition width");
			checkEq(t->height(), 5, "exit transition height");
		} else {
			check(false, "only regular entrance/exit transitions");
		}
	}

	// Doors: the entry door at the arena's bottom, the locked one at its top.
	checkEq(level->map[levels::CityBossLevel::bottomDoor],
	        levels::Terrain::DOOR, "bottom door is open after build");
	checkEq(level->map[levels::CityBossLevel::topDoor],
	        levels::Terrain::LOCKED_DOOR, "top door is locked after build");

	// Throne arena.
	checkEq(level->map[levels::CityBossLevel::throne],
	        levels::Terrain::CUSTOM_DECO, "throne is the custom deco tile");
	checkEq(level->map[7 + 30 * 15], levels::Terrain::CUSTOM_DECO_EMPTY,
	        "arena carpet above the throne");
	checkEq(level->map[7 + 32 * 15], levels::Terrain::CUSTOM_DECO_EMPTY,
	        "arena carpet below the throne");
	checkEq(level->map[7 + 33 * 15], levels::Terrain::CUSTOM_DECO_EMPTY,
	        "throne approach carpet");
	for (int i = 0; i < 4; i++) {
		checkEq(level->map[levels::CityBossLevel::pedestals[i]],
		        levels::Terrain::PEDESTAL, "pedestal tile");
	}
	checkEq(level->map[3 + 31 * 15], levels::Terrain::STATUE, "left statue");
	checkEq(level->map[4 + 31 * 15], levels::Terrain::STATUE,
	        "inner left statue");
	checkEq(level->map[10 + 31 * 15], levels::Terrain::STATUE,
	        "inner right statue");
	checkEq(level->map[11 + 31 * 15], levels::Terrain::STATUE,
	        "right statue");

	// The diamond is painted EMPTY (then decorated); the arena corners stay
	// wall the diamond never reaches.
	{
		const int tile = level->map[2 + 31 * 15];
		check(tile == levels::Terrain::EMPTY ||
		          tile == levels::Terrain::EMPTY_DECO,
		      "arena centre row is open");
	}
	{
		const int corner = level->map[1 + 25 * 15];
		// Depth 20 makes CityPainter decorate every eligible wall, so the
		// corner may be WALL_DECO; the arena fill never reaches it either way.
		check(corner == levels::Terrain::WALL ||
		          corner == levels::Terrain::WALL_DECO,
		      "arena corner stays wall");
	}

	// Exit hallway: chasm border, EXIT stripe, corridor, and the pillars that
	// are painted last.
	checkEq(level->map[0], levels::Terrain::CHASM, "exit hallway border chasm");
	checkEq(level->map[4 + 5 * 15], levels::Terrain::EXIT, "exit stripe");
	{
		const int tile = level->map[4 + 12 * 15];
		check(tile == levels::Terrain::EMPTY ||
		          tile == levels::Terrain::EMPTY_DECO,
		      "exit corridor floor");
	}
	checkEq(level->map[1 + 2 * 15], levels::Terrain::WALL, "left pillar 0");
	checkEq(level->map[2 + 3 * 15], levels::Terrain::WALL, "left pillar 0 b");
	checkEq(level->map[1 + 17 * 15], levels::Terrain::WALL,
	        "left pillar 3");
	checkEq(level->map[12 + 2 * 15], levels::Terrain::WALL, "right pillar 0");
	checkEq(level->map[13 + 18 * 15], levels::Terrain::WALL,
	        "right pillar 3");

	// Imp shop box: a ShopRoom stand-in, its centre pedestal and two statues.
	check(level->impShop != nullptr, "the Imp shop stand-in exists");
	if (level->impShop != nullptr) {
		checkEq(level->impShop->left, 3, "Imp shop left");
		checkEq(level->impShop->top, 12, "Imp shop top");
		checkEq(level->impShop->right, 11, "Imp shop right");
		checkEq(level->impShop->bottom, 20, "Imp shop bottom");
	}
	checkEq(level->map[7 + 16 * 15], levels::Terrain::PEDESTAL,
	        "Imp shop pedestal");
	checkEq(level->map[5 + 12 * 15], levels::Terrain::STATUE,
	        "Imp shop left statue");
	checkEq(level->map[9 + 12 * 15], levels::Terrain::STATUE,
	        "Imp shop right statue");

	// Entrance room furniture.
	checkEq(level->map[4 + 40 * 15], levels::Terrain::BOOKSHELF,
	        "entry bookshelf column");
	checkEq(level->map[7 + 38 * 15], levels::Terrain::CUSTOM_DECO_EMPTY,
	        "entry carpet column");
	checkEq(level->map[6 + 40 * 15], levels::Terrain::STATUE,
	        "entry statue row");
}

void testBuildDeterminism() {
	resetWorld();
	spdn::Dungeon::depth = 20;

	const spd::Ref<levels::CityBossLevel> a = buildCityBoss(0x5EED);
	const spd::Ref<levels::CityBossLevel> b = buildCityBoss(0x5EED);
	const spd::Ref<levels::CityBossLevel> c = buildCityBoss(0x1234);

	check(a->map == b->map, "same seed -> identical CityBossLevel map");
	check(a->map != c->map,
	      "different seed -> different CityBossLevel map");
}

// ---------------------------------------------------------------------------
// 3. seal() / unseal()
// ---------------------------------------------------------------------------

void testSealUnseal() {
	resetWorld();
	spdn::Dungeon::depth = 20;

	const spd::Ref<levels::CityBossLevel> level = buildCityBoss(0x5EED);
	spdn::Dungeon::level = level;

	const spd::Ref<TestHeroChar> hero = spd::makeRef<TestHeroChar>();
	hero->pos = 500;  // inside the arena, below the locked top door
	hero->HP = hero->HT = 100;
	g_hero = hero.get();
	spdn::Dungeon::setHeroCharProvider(&heroProvider);
	spdn::Dungeon::setObserveHookForTest(&countingObserve);

	const bool oldBadge = spdn::Statistics::qualifiedForBossChallengeBadge;
	spdn::Statistics::qualifiedForBossChallengeBadge = false;
	g_observes = 0;

	// occupyCell triggers the seal: the hero is below the locked top door and
	// the bottom door is still open.
	level->occupyCell(*hero);

	check(level->locked, "occupyCell sealed the boss floor");
	checkEq(g_observes, 1, "seal observed the map once");
	check(spdn::Statistics::qualifiedForBossChallengeBadge,
	      "seal sets the boss-challenge badge flag");
	check(hero->buff(kLockedFloorName) != nullptr,
	      "seal attaches LockedFloor to the hero");
	checkEq(level->map[levels::CityBossLevel::bottomDoor],
	        levels::Terrain::LOCKED_DOOR, "seal locks the bottom door");

	const spd::Ref<mobs::Mob> king = level->getKing();
	check(king != nullptr, "seal spawns a DwarfKing");
	if (king != nullptr) {
		check(std::strcmp(king->javaClassName(), kDwarfKingName) == 0,
		      "the spawned king is a DwarfKing");
		checkEq(king->pos, levels::CityBossLevel::throne,
		        "the king starts on the throne");
		check(king->state == king->WANDERING, "the king starts WANDERING");
		checkEq(king->target, hero->pos, "the king is beckoned to the hero");
	}
	checkEq(countMobsNamed(*level, kDwarfKingName), 1, "one king");

	// A second occupyCell does not seal again (bottom door is locked now).
	level->occupyCell(*hero);
	checkEq(countMobsNamed(*level, kDwarfKingName), 1,
	        "an already-locked door does not spawn a second king");
	checkEq(g_observes, 1, "no second observe");

	// unseal: both doors open, LockedFloor detached (locked was true).
	level->unseal();
	check(!level->locked, "unseal clears the locked flag");
	checkEq(g_observes, 2, "unseal observed the map once");
	checkEq(level->map[levels::CityBossLevel::bottomDoor],
	        levels::Terrain::DOOR, "unseal opens the bottom door");
	checkEq(level->map[levels::CityBossLevel::topDoor],
	        levels::Terrain::DOOR, "unseal opens the top door");
	check(hero->buff(kLockedFloorName) == nullptr,
	      "unseal detaches LockedFloor");

	// After unseal the top door is open, so occupyCell no longer seals.
	level->occupyCell(*hero);
	checkEq(countMobsNamed(*level, kDwarfKingName), 1,
	        "an open top door does not seal");

	// A non-hero char below the (re-locked) top door does not seal either.
	level->map[levels::CityBossLevel::topDoor] =
		levels::Terrain::LOCKED_DOOR;
	const spd::Ref<TestHeroChar> notHero = spd::makeRef<TestHeroChar>();
	notHero->pos = 500;
	level->occupyCell(*notHero);
	checkEq(countMobsNamed(*level, kDwarfKingName), 1,
	        "a non-hero does not seal");

	spdn::Statistics::qualifiedForBossChallengeBadge = oldBadge;
	spdn::Dungeon::setHeroCharProvider(nullptr);
	g_hero = nullptr;
	spdn::Dungeon::setObserveHookForTest(nullptr);
}

// ---------------------------------------------------------------------------
// 4. getSummoningPos() / getKing()
// ---------------------------------------------------------------------------

void testSummoningPositions() {
	resetWorld();
	spdn::Dungeon::depth = 20;

	const spd::Ref<levels::CityBossLevel> level = buildCityBoss(0x5EED);
	spdn::Dungeon::level = level;

	// No king yet: getKing() is null (getSummoningPos() would NPE, a documented
	// fatal path).
	check(level->getKing() == nullptr, "no king before sealing");

	const spd::Ref<TestHeroChar> hero = spd::makeRef<TestHeroChar>();
	hero->pos = 500;
	g_hero = hero.get();
	spdn::Dungeon::setHeroCharProvider(&heroProvider);
	spdn::Dungeon::setObserveHookForTest(&countingObserve);

	const bool oldBadge = spdn::Statistics::qualifiedForBossChallengeBadge;

	// First seal: the locked flag is false, so the LockedFloor branch runs.
	level->seal();

	const spd::Ref<mobs::Mob> king = level->getKing();
	check(king != nullptr, "seal produced a king for the summoning test");

	// -fno-rtti: the dotted Java name is the port's class identity, so check
	// it before downcasting the Mob to DwarfKing.
	mobs::DwarfKing* dk = nullptr;
	if (king != nullptr &&
	    std::strcmp(king->javaClassName(), kDwarfKingName) == 0) {
		dk = static_cast<mobs::DwarfKing*>(king.get());
	}
	check(dk != nullptr, "the king is a DwarfKing");

	if (dk != nullptr) {
		// Three pedestals are busy, so the fourth is the only choice.
		for (int i = 0; i < 3; i++) {
			const spd::Ref<mobs::DwarfKing::Summoning> s =
				spd::makeRef<mobs::DwarfKing::Summoning>();
			s->pos = levels::CityBossLevel::pedestals[i];
			s->delay = 5;
			s->summon = kDKGhoulName;
			check(s->attachTo(*king), "a Summoning attaches to the king");
		}

		checkEq(level->getSummoningPos(),
		        levels::CityBossLevel::pedestals[3],
		        "getSummoningPos skips busy pedestals");
		checkEq(dk->summoningPos(), levels::CityBossLevel::pedestals[3],
		        "DwarfKing's arena seam agrees with the level");

		const spd::Ref<mobs::DwarfKing::Summoning> last =
			spd::makeRef<mobs::DwarfKing::Summoning>();
		last->pos = levels::CityBossLevel::pedestals[3];
		last->delay = 5;
		last->summon = kDKGhoulName;
		check(last->attachTo(*king), "the fourth Summoning attaches");

		checkEq(level->getSummoningPos(), -1,
		        "no pedestal left -> getSummoningPos is -1");
		checkEq(dk->summoningPos(), -1,
		        "DwarfKing's seam also reports -1");

		// buffs(kSummoning) is what both implementations iterate.
		checkEq(static_cast<long long>(king->buffs(kSummoningName).size()), 4,
		        "four pending Summoning buffs");
	}

	spdn::Statistics::qualifiedForBossChallengeBadge = oldBadge;
	spdn::Dungeon::setHeroCharProvider(nullptr);
	g_hero = nullptr;
	spdn::Dungeon::setObserveHookForTest(nullptr);
}

// ---------------------------------------------------------------------------
// 5. randomRespawnCell()
// ---------------------------------------------------------------------------

void testCityBossRespawnCell() {
	resetWorld();
	spdn::Dungeon::depth = 20;

	const spd::Ref<levels::CityBossLevel> level = buildCityBoss(0x5EED);
	level->buildFlagMaps();

	const int entrance = level->entrance();
	const int cell = level->randomRespawnCell(nullptr);
	check(cell != -1, "CityBossLevel finds a respawn cell");

	bool isNeighbour = false;
	for (const int32_t i : watabou::PathFinder::NEIGHBOURS8) {
		if (cell == entrance + i) isNeighbour = true;
	}
	check(isNeighbour, "the respawn cell is an entrance neighbour");
	if (cell >= 0) {
		check(level->passable[static_cast<size_t>(cell)] != 0,
		      "the respawn cell is passable");
	}

	// Wall in every neighbour: no candidates -> -1.
	for (const int32_t i : watabou::PathFinder::NEIGHBOURS8) {
		level->map[static_cast<size_t>(entrance + i)] = levels::Terrain::WALL;
	}
	level->buildFlagMaps();
	checkEq(level->randomRespawnCell(nullptr), -1,
	        "no passable neighbour -> -1");
}

void testLastShopRespawnCell() {
	resetWorld();
	spdn::Dungeon::depth = 26;

	class RespawnProbeLastShop : public levels::LastShopLevel {
	public:
		void setEntranceRoom(const spd::Ref<rooms::Room>& r) {
			roomEntrance = r;
		}
	};

	const spd::Ref<RespawnProbeLastShop> level =
		spd::makeRef<RespawnProbeLastShop>();
	level->setSize(10, 10);

	const spd::Ref<rooms::standard::entrance::EntranceRoom> room =
		spd::makeRef<rooms::standard::entrance::EntranceRoom>();
	room->set(1, 1, 5, 5);
	level->setEntranceRoom(room);

	for (int y = 1; y <= 5; y++) {
		for (int x = 1; x <= 5; x++) {
			level->map[static_cast<size_t>(x + y * 10)] =
				levels::Terrain::EMPTY;
		}
	}
	level->buildFlagMaps();

	Random::pushGenerator(0x5EED);
	const int cell = level->randomRespawnCell(nullptr);
	Random::popGenerator();
	check(cell != -1, "LastShopLevel finds a respawn cell");

	bool inRoom = false;
	for (const watabou::Point& p : room->getPoints()) {
		if (cell == p.x + p.y * 10) inRoom = true;
	}
	check(inRoom, "the respawn cell is one of roomEntrance's points");

	// No passable point in the room -> -1.
	for (int y = 1; y <= 5; y++) {
		for (int x = 1; x <= 5; x++) {
			level->map[static_cast<size_t>(x + y * 10)] =
				levels::Terrain::WALL;
		}
	}
	level->buildFlagMaps();
	checkEq(level->randomRespawnCell(nullptr), -1,
	        "an all-wall entrance room -> -1");
}

// ---------------------------------------------------------------------------
// 6. tileName() / tileDesc()
// ---------------------------------------------------------------------------

template <class LevelT>
void checkCityTileText(const std::string& label) {
	LevelT level;
	const std::string noText = messages::Messages::NO_TEXT_FOUND;

	const spd::String waterName = level.tileName(levels::Terrain::WATER);
	check(!(waterName == level.Level::tileName(levels::Terrain::WATER)),
	      label + " tileName(WATER) overrides Level");
	check(waterName.str() != noText,
	      label + " tileName(WATER) finds the bundle");

	const spd::String highGrassName =
		level.tileName(levels::Terrain::HIGH_GRASS);
	check(!(highGrassName ==
	        level.Level::tileName(levels::Terrain::HIGH_GRASS)),
	      label + " tileName(HIGH_GRASS) overrides Level");
	check(!(highGrassName == waterName),
	      label + " WATER and HIGH_GRASS have distinct names");

	const spd::String decoName =
		level.tileName(levels::Terrain::REGION_DECO);
	check(decoName == level.tileName(levels::Terrain::REGION_DECO_ALT),
	      label + " both region decorations share one name");
	check(!(decoName ==
	        level.Level::tileName(levels::Terrain::REGION_DECO)),
	      label + " tileName(REGION_DECO) overrides Level");

	check(level.tileName(levels::Terrain::EMPTY) ==
	          level.Level::tileName(levels::Terrain::EMPTY),
	      label + " tileName falls back to Level for other tiles");

	const spd::String entranceDesc =
		level.tileDesc(levels::Terrain::ENTRANCE);
	check(!(entranceDesc ==
	        level.Level::tileDesc(levels::Terrain::ENTRANCE)),
	      label + " tileDesc(ENTRANCE) overrides Level");
	check(entranceDesc.str() != noText,
	      label + " tileDesc(ENTRANCE) finds the bundle");
	check(level.tileDesc(levels::Terrain::ENTRANCE_SP) == entranceDesc,
	      label + " ENTRANCE and ENTRANCE_SP share one description");

	check(!(level.tileDesc(levels::Terrain::EXIT) ==
	        level.Level::tileDesc(levels::Terrain::EXIT)),
	      label + " tileDesc(EXIT) overrides Level");

	const spd::String wallDecoDesc =
		level.tileDesc(levels::Terrain::WALL_DECO);
	check(wallDecoDesc == level.tileDesc(levels::Terrain::EMPTY_DECO),
	      label + " WALL_DECO and EMPTY_DECO share the deco description");

	const spd::String statueDesc =
		level.tileDesc(levels::Terrain::STATUE);
	check(statueDesc == level.tileDesc(levels::Terrain::STATUE_SP),
	      label + " STATUE and STATUE_SP share one description");
	check(!(statueDesc ==
	        level.Level::tileDesc(levels::Terrain::STATUE)),
	      label + " tileDesc(STATUE) overrides Level");

	const spd::String bookshelfDesc =
		level.tileDesc(levels::Terrain::BOOKSHELF);
	check(!bookshelfDesc.str().empty() && bookshelfDesc.str() != noText,
	      label + " tileDesc(BOOKSHELF) uses the bundle");

	const spd::String decoDesc =
		level.tileDesc(levels::Terrain::REGION_DECO);
	check(decoDesc == level.tileDesc(levels::Terrain::REGION_DECO_ALT),
	      label + " both region decorations share one description");

	check(level.tileDesc(levels::Terrain::EMPTY) ==
	          level.Level::tileDesc(levels::Terrain::EMPTY),
	      label + " tileDesc falls back to Level for other tiles");
}

void testTileText() {
	checkCityTileText<levels::CityBossLevel>("CityBossLevel");
	checkCityTileText<levels::LastShopLevel>("LastShopLevel");
}

// ---------------------------------------------------------------------------
// 7. LastShopLevel properties, rooms, painter, createItems
// ---------------------------------------------------------------------------

class ProbeLastShop : public levels::LastShopLevel {
public:
	using levels::LastShopLevel::builder;
	using levels::LastShopLevel::createItems;
	using levels::LastShopLevel::initRooms;
	using levels::LastShopLevel::painter;

	spd::Ref<rooms::Room> entranceRoom() const { return roomEntrance; }
	spd::Ref<rooms::Room> exitRoom() const { return roomExit; }
};

void testLastShopProperties() {
	resetWorld();
	spdn::Dungeon::depth = 26;

	levels::LastShopLevel level;
	checkEq(level.color1, 0x4b6636, "LastShop color1");
	checkEq(level.color2, 0xf2f2f2, "LastShop color2");
	check(std::strcmp(level.javaClassName(), kLastShopName) == 0,
	      "LastShop javaClassName");
	check(std::strcmp(level.tilesTex(), Assets::Environment::TILES_CITY) == 0, "LastShop tilesTex matches Java");
	check(std::strcmp(level.waterTex(), Assets::Environment::WATER_CITY) == 0, "LastShop waterTex matches Java");

	check(level.createMob() == nullptr, "LastShop createMob is null");
	check(level.addRespawner() == nullptr,
	      "LastShop addRespawner is null");
}

void testLastShopInitRooms() {
	resetWorld();
	spdn::Dungeon::depth = 26;

	ProbeLastShop level;
	Random::pushGenerator(0x5EED);
	const ProbeLastShop::RoomList roomList = level.initRooms();
	Random::popGenerator();

	// Java's list is EntranceRoom, ImpShopRoom, ExitRoom; the unported shop is
	// omitted, so two rooms remain.
	checkEq(static_cast<long long>(roomList.size()), 2,
	        "LastShop initRooms has entrance and exit");
	if (roomList.size() == 2) {
		check(roomList.get(0) == level.entranceRoom(),
		      "the first room is roomEntrance");
		check(roomList.get(1) == level.exitRoom(),
		      "the last room is roomExit");
	}
	check(level.entranceRoom() != nullptr, "roomEntrance is set");
	check(level.entranceRoom()->isInstanceOf(
	          rooms::standard::entrance::EntranceRoom::JAVA_CLASS_NAME),
	      "roomEntrance is an EntranceRoom");
	check(level.exitRoom() != nullptr, "roomExit is set");
	// ExitRoom has no isInstanceOf override, so the exact runtime class is its
	// javaClassName().
	check(std::strcmp(level.exitRoom()->javaClassName(),
	                  rooms::standard::exit::ExitRoom::JAVA_CLASS_NAME) == 0,
	      "roomExit is an ExitRoom");

	for (const spd::Ref<rooms::Room>& r : roomList) {
		check(!r->isInstanceOf(
		          rooms::special::ShopRoom::JAVA_CLASS_NAME),
		      "no ImpShopRoom stand-in is in LastShop's list");
	}

	// builder() is Java's LineBuilder configuration. LineBuilder exposes no
	// runtime name (Builder is not a Bundlable), so only the non-null result
	// can be checked here; the level-generation suite covers its behaviour.
	const spd::Ref<levels::builders::Builder> b = level.builder();
	check(b != nullptr, "LastShop builder is non-null");
}

// Paints two connected plain rooms with `p` on a seeded generator.
template <class LevelT>
std::vector<int32_t> paintMap(painters::Painter& p, int64_t seed) {
	Random::resetGenerators();
	Random::pushGenerator(seed);

	PlainRoom first;
	PlainRoom second;
	// Share the x=9 edge so Room::addNeigbour() sees a zero-width intersect.
	first.set(0, 0, 9, 9);
	second.set(9, 0, 18, 9);
	(void)first.connect(second);

	spd::ArrayList<rooms::Room*> roomList;
	roomList.add(&first);
	roomList.add(&second);

	LevelT level;
	const bool painted = p.paint(level, roomList);

	std::vector<int32_t> result = level.map;
	Random::popGenerator();
	check(painted, "the paint pass succeeds");
	return result;
}

void testLastShopPainter() {
	resetWorld();
	spdn::Dungeon::depth = 16;

	ProbeLastShop level;
	const spd::Ref<painters::Painter> actual = level.painter();
	check(actual != nullptr, "LastShop painter is non-null");

	const int64_t seeds[] = {0x9A1D, 0x5EED};
	for (const int64_t seed : seeds) {
		painters::CityPainter reference;
		reference.setWater(0.10f, 4).setGrass(0.10f, 3);
		// LastShop's painter does not configure traps (nTraps stays 0), so
		// the reference must not either.
		const std::vector<int32_t> got =
			paintMap<levels::LastShopLevel>(*actual, seed);
		const std::vector<int32_t> want =
			paintMap<levels::LastShopLevel>(reference, seed);
		check(got == want,
		      "LastShop painter matches CityPainter at 0.10/4 + 0.10/3");
	}
}

void testLastShopCreateItemsRng() {
	resetWorld();
	spdn::Dungeon::depth = 26;

	ProbeLastShop level;

	Random::resetGenerators();
	Random::pushGenerator(0x5EED);
	level.createItems();
	const int after = Random::Int(1000);
	Random::popGenerator();

	Random::resetGenerators();
	Random::pushGenerator(0x5EED);
	(void)Random::Long();
	const int want = Random::Int(1000);
	Random::popGenerator();

	checkEq(after, want,
	        "createItems consumes exactly one Random.Long() (Bones guard)");
}

// ---------------------------------------------------------------------------
// 8. Registry and bundle round-trips
// ---------------------------------------------------------------------------

void testRegistry() {
	resetWorld();

	// Force both TUs into the link before asking the registry.
	const spd::Ref<levels::CityBossLevel> boss =
		spd::makeRef<levels::CityBossLevel>();
	const spd::Ref<levels::LastShopLevel> shop =
		spd::makeRef<levels::LastShopLevel>();
	(void)boss;
	(void)shop;

	const char* const names[] = {kCityBossName, kLastShopName};
	for (const char* const name : names) {
		const spd::Ref<spd::Bundlable> owned(spd::newInstance(name));
		check(owned != nullptr, "the registry resolves the level");
		if (owned != nullptr) {
			check(std::strcmp(owned->javaClassName(), name) == 0,
			      "registry identity is the Java name");
		}
	}
}

void testCityBossBundleRoundTrip() {
	resetWorld();
	spdn::Dungeon::depth = 20;

	const spd::Ref<levels::CityBossLevel> source = buildCityBoss(0x5EED);
	spdn::Dungeon::level = source;

	spd::Bundle outer;
	outer.putBundlable("level", source.get());
	check(outer.contains("level"), "the level was written");

	spd::Bundle levelBundle = outer.getBundle("level");
	check(levelBundle.contains("imp_shop"),
	      "the Imp shop stand-in is saved under Java's key");

	levels::CityBossLevel restored;
	restored.restoreFromBundle(levelBundle);

	checkEq(restored.width(), 15, "restored width");
	checkEq(restored.height(), 48, "restored height");
	check(restored.map == source->map, "restored map matches the build");
	checkEq(restored.transitions.size(), 2, "restored transitions");
	check(!restored.locked, "a fresh build is not locked");
	check(restored.impShop != nullptr, "the Imp shop stand-in restored");
	if (restored.impShop != nullptr) {
		checkEq(restored.impShop->left, 3, "restored Imp shop left");
		checkEq(restored.impShop->top, 12, "restored Imp shop top");
		checkEq(restored.impShop->right, 11, "restored Imp shop right");
		checkEq(restored.impShop->bottom, 20, "restored Imp shop bottom");
	}
	check(restored.map[levels::CityBossLevel::topDoor] ==
	          levels::Terrain::LOCKED_DOOR,
	      "the restored map keeps the locked top door");

	spdn::Dungeon::level = nullptr;
}

}  // namespace

int main() {
	// Pull the generated class registry out of the static library: findClass()
	// is a runtime lookup, which the linker cannot see.
	(void)spd::registeredClassCount();

	const int32_t oldDepth = spdn::Dungeon::depth;
	const int32_t oldBranch = spdn::Dungeon::branch;

	testStaticArena();
	testBuildGeometry();
	testBuildDeterminism();
	testSealUnseal();
	testSummoningPositions();
	testCityBossRespawnCell();
	testLastShopRespawnCell();
	testTileText();
	testLastShopProperties();
	testLastShopInitRooms();
	testLastShopPainter();
	testLastShopCreateItemsRng();
	testRegistry();
	testCityBossBundleRoundTrip();

	spdn::Dungeon::depth = oldDepth;
	spdn::Dungeon::branch = oldBranch;

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures,
		             g_checks);
		return 1;
	}
	std::printf("test_city_boss_level: all %d checks passed\n", g_checks);
	return 0;
}
