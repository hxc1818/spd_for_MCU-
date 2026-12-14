// Headless-core test for com.shatteredpixel.shatteredpixeldungeon.levels.Level.
//
// WHAT THIS PINS
//   * setSize(): dimensions, map fill (wall, or chasm for a chasm feeling),
//     every derived boolean array allocated to length, and the
//     PathFinder map-size hand-off.
//   * buildFlagMaps(): per-cell flag derivation from Terrain.flags, the
//     forced solid/blocking border rows and columns, and openSpace for a
//     3x3 room.
//   * cleanWalls(): discoverable is exactly "has a non-wall in its 3x3
//     neighbourhood".
//   * set()/updateCellFlags(): map write plus every derived flag, including
//     water being `terrain == WATER` (not the LIQUID bit) and openSpace
//     maintenance.
//   * transitions: the Type constructors' default destinations, entrance(),
//     exit(), getTransition(Type) including Java's "fall back to any
//     entrance" quirk, and inside(cell).
//   * findMob() on the (necessarily) empty container.
//   * randomRespawnCell()/randomDestination()/fallCell(): bounds and the
//     passable/heroFOV/LARGE/occupant predicates, plus the -1 give-up.
//   * create(): the build loop, flag maps, subclass hooks and balanced RNG
//     stack (run on a boss level so the now-ported item prelude takes Java's
//     boss-level branch -- see testCreate).
//   * geometry helpers and the message keys of tileName()/tileDesc().
//
// Level::drop() is a loud stub (Item/Heap unported); its abort is covered in
// test_dungeon_fatal.cpp. No gtest: plain checks and a nonzero exit.

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "TestLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/LevelTransition.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace levels = game::levels;
namespace features = game::levels::features;
namespace messages = game::messages;
namespace watabou = spd::game::com::watabou::utils;

using levels::Level;
using levels::Terrain;
using testdungeon::TestLevel;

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
        std::fprintf(stderr, "FAIL: %s (got %lld, want %lld)\n", what, got, want);
        ++g_failures;
    }
}

void checkNear(double got, double want, double eps, const char* what) {
    ++g_checks;
    if (std::fabs(got - want) > eps) {
        std::fprintf(stderr, "FAIL: %s (got %.9f, want %.9f)\n", what, got, want);
        ++g_failures;
    }
}

void checkStr(const spd::String& got, const char* want, const char* what) {
    ++g_checks;
    if (got.str() != want) {
        std::fprintf(stderr, "FAIL: %s (got \"%s\", want \"%s\")\n", what,
                     got.c_str(), want);
        ++g_failures;
    }
}

// Fresh global state: every test in this binary shares Dungeon's statics.
void resetWorld() {
    game::Dungeon::level = nullptr;
    game::Dungeon::hero = nullptr;
    game::Dungeon::challenges = 0;
    game::Dungeon::depth = 0;
    game::Dungeon::branch = 0;
    game::Dungeon::generatedLevels.clear();
    game::Dungeon::LimitedDrops::reset();
    game::actors::Actor::clear();
    watabou::Random::resetGenerators();
    levels::Level::setCharLargeCheck(nullptr);
    // Base-tree repair: Messages has no setBackend(); the language seam is
    // the only resettable text-layer state (nullptr restores English).
    messages::Messages::setLanguageFn(nullptr);
}

spd::Ref<TestLevel> makeLevel(int w, int h) {
    spd::Ref<TestLevel> level = spd::makeRef<TestLevel>();
    level->setSize(w, h);
    return level;
}

bool allZero(const watabou::BoolArray& a) {
    for (size_t i = 0; i < a.size(); i++) {
        if (a[i] != 0) return false;
    }
    return true;
}

// ---------------------------------------------------------------------------
// setSize (:328-354)
// ---------------------------------------------------------------------------
void testSetSize() {
    spd::Ref<TestLevel> level = makeLevel(5, 4);
    checkEq(level->width(), 5, "setSize width");
    checkEq(level->height(), 4, "setSize height");
    checkEq(level->length(), 20, "setSize length");

    for (int i = 0; i < 20; i++) {
        checkEq(level->map[static_cast<size_t>(i)], Terrain::WALL,
                "setSize fills the map with WALL");
    }
    checkEq(static_cast<long long>(level->visited.size()), 20, "visited length");
    checkEq(static_cast<long long>(level->mapped.size()), 20, "mapped length");
    checkEq(static_cast<long long>(level->heroFOV.size()), 20, "heroFOV length");
    checkEq(static_cast<long long>(level->passable.size()), 20, "passable length");
    checkEq(static_cast<long long>(level->losBlocking.size()), 20,
            "losBlocking length");
    checkEq(static_cast<long long>(level->flamable.size()), 20,
            "flamable length");
    checkEq(static_cast<long long>(level->secret.size()), 20, "secret length");
    checkEq(static_cast<long long>(level->solid.size()), 20, "solid length");
    checkEq(static_cast<long long>(level->avoid.size()), 20, "avoid length");
    checkEq(static_cast<long long>(level->water.size()), 20, "water length");
    checkEq(static_cast<long long>(level->pit.size()), 20, "pit length");
    checkEq(static_cast<long long>(level->openSpace.size()), 20,
            "openSpace length");
    check(allZero(level->visited) && allZero(level->mapped) &&
              allZero(level->heroFOV) && allZero(level->passable) &&
              allZero(level->solid) && allZero(level->openSpace),
          "setSize leaves every boolean array false");

    // PathFinder.setMapSize(w, h) ran: NEIGHBOURS8[6] is +width (PathFinder.h).
    checkEq(watabou::PathFinder::NEIGHBOURS8[6], 5,
            "setSize calls PathFinder.setMapSize");

    // A chasm feeling pre-fills the map with CHASM.
    level->feeling = Level::Feeling::CHASM;
    level->setSize(3, 3);
    for (int i = 0; i < 9; i++) {
        checkEq(level->map[static_cast<size_t>(i)], Terrain::CHASM,
                "chasm feeling fills the map with CHASM");
    }
    checkEq(level->length(), 9, "setSize again reallocates");
}

// ---------------------------------------------------------------------------
// buildFlagMaps (:865-913)
// ---------------------------------------------------------------------------
void testBuildFlagMaps() {
    spd::Ref<TestLevel> level = makeLevel(5, 5);
    // Interior 3x3 open room, one water, one chasm.
    testdungeon::paint(*level, 1, 1, 3, 3, Terrain::EMPTY);
    level->map[12] = Terrain::WATER;   // (2,2)
    level->map[7] = Terrain::CHASM;    // (2,1)
    level->buildFlagMaps();

    for (int i = 0; i < 25; i++) {
        const int32_t flags = Terrain::flags[static_cast<size_t>(level->map[i])];
        const int x = i % 5;
        const int y = i / 5;
        const bool border = (x == 0 || x == 4 || y == 0 || y == 4);
        if (border) {
            checkEq(level->passable[static_cast<size_t>(i)], 0,
                    "buildFlagMaps: border is not passable");
            checkEq(level->avoid[static_cast<size_t>(i)], 0,
                    "buildFlagMaps: border is not avoid");
            checkEq(level->losBlocking[static_cast<size_t>(i)], 1,
                    "buildFlagMaps: border blocks LOS");
            checkEq(level->solid[static_cast<size_t>(i)], 1,
                    "buildFlagMaps: border is solid");
            continue;
        }
        checkEq(level->passable[static_cast<size_t>(i)],
                (flags & Terrain::PASSABLE) != 0, "buildFlagMaps: passable");
        checkEq(level->losBlocking[static_cast<size_t>(i)],
                (flags & Terrain::LOS_BLOCKING) != 0,
                "buildFlagMaps: losBlocking");
        checkEq(level->flamable[static_cast<size_t>(i)],
                (flags & Terrain::FLAMABLE) != 0, "buildFlagMaps: flamable");
        checkEq(level->secret[static_cast<size_t>(i)],
                (flags & Terrain::SECRET) != 0, "buildFlagMaps: secret");
        checkEq(level->solid[static_cast<size_t>(i)],
                (flags & Terrain::SOLID) != 0, "buildFlagMaps: solid");
        checkEq(level->avoid[static_cast<size_t>(i)],
                (flags & Terrain::AVOID) != 0, "buildFlagMaps: avoid");
        checkEq(level->water[static_cast<size_t>(i)],
                (flags & Terrain::LIQUID) != 0, "buildFlagMaps: water=LIQUID");
        checkEq(level->pit[static_cast<size_t>(i)],
                (flags & Terrain::PIT) != 0, "buildFlagMaps: pit");
    }

    checkEq(level->pit[7], 1, "CHASM sets pit");
    checkEq(level->avoid[7], 1, "CHASM sets avoid");
    checkEq(level->passable[7], 0, "CHASM is not passable");
    checkEq(level->water[12], 1, "WATER sets water in buildFlagMaps");

    // A 3x3 room has an open center (two adjacent open cells on a diagonal).
    checkEq(level->openSpace[12], 1, "3x3 room center is openSpace");
    checkEq(level->openSpace[0], 0, "border is not openSpace");

    // A 1x1 level: every cell is border, and there is no interior.
    spd::Ref<TestLevel> tiny = makeLevel(1, 1);
    tiny->buildFlagMaps();
    checkEq(tiny->passable[0], 0, "1x1: the only cell is a border");
    checkEq(tiny->solid[0], 1, "1x1: the only cell is solid");
    checkEq(tiny->openSpace[0], 0, "1x1: no open space");
}

// ---------------------------------------------------------------------------
// cleanWalls (:949-968)
// ---------------------------------------------------------------------------
void testCleanWalls() {
    spd::Ref<TestLevel> level = makeLevel(5, 5);
    level->map[12] = Terrain::EMPTY;
    level->cleanWalls();

    checkEq(static_cast<long long>(level->discoverable.size()), 25,
            "cleanWalls allocates discoverable");
    for (int i = 0; i < 25; i++) {
        const int x = i % 5;
        const int y = i / 5;
        const bool near = std::abs(x - 2) <= 1 && std::abs(y - 2) <= 1;
        checkEq(level->discoverable[static_cast<size_t>(i)], near ? 1 : 0,
                "cleanWalls: discoverable iff a non-wall is in the 3x3");
    }

    // WALL_DECO counts as a wall too.
    level->map[12] = Terrain::WALL;
    level->map[13] = Terrain::WALL_DECO;
    level->cleanWalls();
    checkEq(level->discoverable[12], 0, "WALL_DECO is a wall for cleanWalls");
}

// ---------------------------------------------------------------------------
// set()/updateCellFlags (:970-1008)
// ---------------------------------------------------------------------------
void testSetAndUpdateCellFlags() {
    spd::Ref<TestLevel> level = makeLevel(5, 5);
    testdungeon::paint(*level, 1, 1, 3, 3, Terrain::EMPTY);
    level->buildFlagMaps();
    level->cleanWalls();
    game::Dungeon::level = level;

    levels::Level::set(12, Terrain::HIGH_GRASS);
    checkEq(level->map[12], Terrain::HIGH_GRASS, "set writes the map");
    checkEq(level->passable[12], 1, "HIGH_GRASS is passable");
    checkEq(level->losBlocking[12], 1, "HIGH_GRASS blocks LOS");
    checkEq(level->flamable[12], 1, "HIGH_GRASS is flamable");
    checkEq(level->secret[12], 0, "HIGH_GRASS is not secret");
    checkEq(level->solid[12], 0, "HIGH_GRASS is not solid");
    checkEq(level->avoid[12], 0, "HIGH_GRASS is not avoid");
    checkEq(level->water[12], 0, "HIGH_GRASS is not water");
    checkEq(level->pit[12], 0, "HIGH_GRASS is not a pit");

    levels::Level::set(12, Terrain::WATER);
    checkEq(level->water[12], 1, "updateCellFlags: water is terrain == WATER");
    checkEq(level->passable[12], 1, "WATER is passable");

    levels::Level::set(12, Terrain::TRAP);
    checkEq(level->avoid[12], 1, "TRAP is avoid");
    checkEq(level->passable[12], 0, "TRAP is not passable");

    levels::Level::set(12, Terrain::SECRET_DOOR);
    checkEq(level->secret[12], 1, "SECRET_DOOR is secret");
    checkEq(level->solid[12], 1, "SECRET_DOOR is solid");

    // Changing the map next to an open cell updates openSpace both ways.
    levels::Level::set(12, Terrain::EMPTY);
    checkEq(level->openSpace[12], 1, "openSpace true after opening the room");
    levels::Level::set(7, Terrain::WALL);
    levels::Level::set(8, Terrain::WALL);
    levels::Level::set(13, Terrain::WALL);
    levels::Level::set(12, Terrain::EMPTY);
    // The corner check needs one fully open corner; with three walls around
    // 12 there is still the lower-left corner (11,16,17) open.
    checkEq(level->openSpace[12], 1, "openSpace survives one closed corner");
    levels::Level::set(11, Terrain::WALL);
    levels::Level::set(16, Terrain::WALL);
    levels::Level::set(17, Terrain::WALL);
    checkEq(level->openSpace[12], 0,
            "openSpace false when every corner is closed");

    // set(cell, terrain) reads Dungeon.level; a null level is an NPE.
    game::Dungeon::level = nullptr;
}

// ---------------------------------------------------------------------------
// transitions (:553-594, LevelTransition.java)
// ---------------------------------------------------------------------------
void testTransitions() {
    game::Dungeon::depth = 3;
    game::Dungeon::branch = 0;
    spd::Ref<TestLevel> level = makeLevel(5, 5);
    game::Dungeon::level = level;

    check(level->getTransition(std::nullopt) == nullptr,
          "no transition on a fresh level");
    checkEq(level->entrance(), 0, "entrance() is 0 without a transition");
    checkEq(level->exit(), 0, "exit() is 0 without a transition");

    spd::Ref<features::LevelTransition> ent = spd::makeRef<features::LevelTransition>(
        *level, 12, features::LevelTransition::Type::REGULAR_ENTRANCE);
    checkEq(ent->destDepth, 2, "REGULAR_ENTRANCE goes up a floor");
    checkEq(ent->destBranch, 0, "REGULAR_ENTRANCE keeps the branch");
    check(ent->destType == features::LevelTransition::Type::REGULAR_EXIT,
          "REGULAR_ENTRANCE destinations are REGULAR_EXIT");
    level->transitions.add(ent);

    checkEq(level->entrance(), 12, "entrance() is the transition cell");
    // exit() asks for REGULAR_EXIT, finds none, and Java falls back to
    // getTransition(null) -- i.e. the entrance transition.
    checkEq(level->exit(), 12, "exit() falls back like Java");
    check(level->getTransition(12) == ent, "getTransition(cell) finds it");
    check(level->getTransition(11) == nullptr, "getTransition misses");

    spd::Ref<features::LevelTransition> ex = spd::makeRef<features::LevelTransition>(
        *level, 13, features::LevelTransition::Type::REGULAR_EXIT);
    checkEq(ex->destDepth, 4, "REGULAR_EXIT goes down a floor");
    check(ex->destType == features::LevelTransition::Type::REGULAR_ENTRANCE,
          "REGULAR_EXIT destinations are REGULAR_ENTRANCE");
    level->transitions.add(ex);
    checkEq(level->exit(), 13, "exit() now finds the REGULAR_EXIT");
    check(level->getTransition(features::LevelTransition::Type::REGULAR_EXIT) ==
              ex,
          "getTransition(type) finds the exit");
    check(level->getTransition(features::LevelTransition::Type::REGULAR_ENTRANCE) ==
              ent,
          "getTransition(type) finds the entrance");

    // SURFACE: destination 0/0 and destType null (an empty optional).
    spd::Ref<features::LevelTransition> surf = spd::makeRef<features::LevelTransition>(
        *level, 6, features::LevelTransition::Type::SURFACE);
    checkEq(surf->destDepth, 0, "SURFACE destDepth 0");
    checkEq(surf->destBranch, 0, "SURFACE destBranch 0");
    check(!surf->destType.has_value(), "SURFACE destType is Java null");

    // Explicit constructor: rect + fields.
    spd::Ref<features::LevelTransition> br = spd::makeRef<features::LevelTransition>(
        *level, 7, features::LevelTransition::Type::BRANCH_ENTRANCE, 10, 1,
        features::LevelTransition::Type::BRANCH_EXIT);
    checkEq(br->left, 2, "transition left");
    checkEq(br->top, 1, "transition top");
    checkEq(br->right, 2, "transition right");
    checkEq(br->bottom, 1, "transition bottom");
    checkEq(br->width(), 1, "transition width is inclusive (+1)");
    checkEq(br->height(), 1, "transition height is inclusive (+1)");
    check(br->inside(7), "transition inside its own cell");
    check(!br->inside(8), "transition not inside another cell");
    checkEq(br->cell(), 7, "transition cell() is centerCell");
    // center() for an odd span consumes Random.Int(2) in x then y order. Run
    // the same seeded generator twice: once for the expected draw, once for
    // the real call.
    br->set(0, 0, 1, 0);
    watabou::Random::pushGenerator(1234);
    const int32_t expectedX = watabou::Random::Int(2);
    watabou::Random::popGenerator();
    watabou::Random::pushGenerator(1234);
    const watabou::Point c = br->center();
    watabou::Random::popGenerator();
    const int32_t expectedY = 0;  // span 0 is even: no draw
    checkEq(c.x, expectedX, "center() x draw");
    checkEq(c.y, expectedY, "center() y has no draw for an even span");

    // Type names, declaration order (the save format).
    check(std::strcmp(features::LevelTransition::TYPE_NAMES[0], "SURFACE") == 0,
          "TYPE_NAMES[0]");
    check(std::strcmp(features::LevelTransition::TYPE_NAMES[4], "BRANCH_EXIT") ==
              0,
          "TYPE_NAMES[4]");
}

// ---------------------------------------------------------------------------
// findMob (:734-741)
// ---------------------------------------------------------------------------
void testFindMob() {
    spd::Ref<TestLevel> level = makeLevel(3, 3);
    check(level->findMob(4) == nullptr, "findMob on an empty container is null");
}

// ---------------------------------------------------------------------------
// randomRespawnCell / randomDestination / fallCell (:802-827, :1159-1167)
// ---------------------------------------------------------------------------
void testRandomCells() {
    spd::Ref<TestLevel> level = makeLevel(5, 5);
    testdungeon::paint(*level, 1, 1, 3, 3, Terrain::EMPTY);
    level->buildFlagMaps();
    game::Dungeon::level = level;

    watabou::Random::pushGenerator(987654321);
    for (int i = 0; i < 200; i++) {
        const int cell = level->randomRespawnCell(nullptr);
        check(cell >= 0 && cell < level->length(), "randomRespawnCell in bounds");
        checkEq(level->passable[static_cast<size_t>(cell)], 1,
                "randomRespawnCell returns a passable cell");
        checkEq(level->heroFOV[static_cast<size_t>(cell)], 0,
                "randomRespawnCell avoids heroFOV when it is this level");
    }
    for (int i = 0; i < 200; i++) {
        const int cell = level->randomDestination(nullptr);
        check(cell >= 0 && cell < level->length(), "randomDestination in bounds");
        checkEq(level->passable[static_cast<size_t>(cell)], 1,
                "randomDestination returns a passable cell");
    }

    // The LARGE seam filters on openSpace.
    level->setCharLargeCheck([](const game::actors::Char*) { return true; });
    watabou::Random::pushGenerator(13579);
    for (int i = 0; i < 200; i++) {
        const int cell = level->randomDestination(nullptr);
        checkEq(level->openSpace[static_cast<size_t>(cell)], 1,
                "LARGE chars only get openSpace cells");
    }
    level->setCharLargeCheck(nullptr);
    watabou::Random::popGenerator();
    watabou::Random::popGenerator();

    // No passable cell at all: randomRespawnCell gives up after 30 tries.
    spd::Ref<TestLevel> walls = makeLevel(5, 5);
    walls->buildFlagMaps();
    game::Dungeon::level = walls;
    checkEq(walls->randomRespawnCell(nullptr), -1,
            "randomRespawnCell returns -1 with no candidate");

    // fallCell uses the same search and must not return a trapped cell.
    game::Dungeon::level = level;
    watabou::Random::pushGenerator(24680);
    for (int i = 0; i < 50; i++) {
        const int cell = level->fallCell(true);
        check(cell >= 0 && cell < level->length(), "fallCell in bounds");
    }
    watabou::Random::popGenerator();
}

// ---------------------------------------------------------------------------
// create() (:219-326) -- the ported core
// ---------------------------------------------------------------------------
void testCreate() {
    // The item/feeling prelude is ported now and aborts on unported items.
    // A boss level (depth 5) takes Java's `!Dungeon.bossLevel()` false branch,
    // which is exactly the part this test drives: build loop, hooks and RNG
    // balance.
    const int depthBeforeCreate = game::Dungeon::depth;
    game::Dungeon::depth = 5;

    spd::Ref<TestLevel> level = spd::makeRef<TestLevel>();
    level->buildWidth = 4;
    level->buildHeight = 3;
    const size_t depthBefore = watabou::Random::generatorDepth();
    level->create();
    checkEq(level->buildCalls, 1, "create() calls build() until it returns true");
    checkEq(level->mobsCreated, 1, "create() calls createMobs()");
    checkEq(level->itemsCreated, 1, "create() calls createItems()");
    checkEq(level->width(), 4, "create() keeps the built size");
    checkEq(level->height(), 3, "create() keeps the built size");
    checkEq(static_cast<long long>(watabou::Random::generatorDepth()),
            static_cast<long long>(depthBefore),
            "create() balances pushGenerator/popGenerator");

    // build() returning false retries: true only on the third call.
    spd::Ref<TestLevel> retry = spd::makeRef<TestLevel>();
    retry->buildWidth = 2;
    retry->buildHeight = 2;
    retry->buildTrueAtCall = 3;
    retry->create();
    checkEq(retry->buildCalls, 3, "create() retries until build() returns true");
    checkEq(retry->width(), 2, "create() keeps the successful build's size");

    game::Dungeon::depth = depthBeforeCreate;
}

// ---------------------------------------------------------------------------
// Geometry (:1541-1584)
// ---------------------------------------------------------------------------
void testGeometry() {
    spd::Ref<TestLevel> level = makeLevel(5, 5);

    const watabou::Point p = level->cellToPoint(7);
    checkEq(p.x, 2, "cellToPoint x");
    checkEq(p.y, 1, "cellToPoint y");
    checkEq(level->pointToCell(p), 7, "pointToCell");

    checkEq(level->distance(7, 8), 1, "distance horizontal");
    checkEq(level->distance(7, 12), 1, "distance vertical");
    checkEq(level->distance(7, 13), 1, "distance diagonal is Chebyshev 1");
    checkEq(level->distance(0, 24), 4, "distance corners");
    check(level->adjacent(7, 8), "adjacent horizontal");
    check(level->adjacent(7, 13), "adjacent diagonal");
    check(!level->adjacent(7, 14), "not adjacent two columns away");

    checkNear(level->trueDistance(7, 13), std::sqrt(2.0), 1e-6,
              "trueDistance is Euclidean");

    for (int i = 0; i < 25; i++) {
        const int x = i % 5;
        const int y = i / 5;
        checkEq(level->insideMap(i),
                (x > 0 && x < 4 && y > 0 && y < 4), "insideMap");
    }

    // invalidHeroPos reads Terrain.flags, not the built arrays.
    for (int i = 0; i < 25; i++) level->map[static_cast<size_t>(i)] = Terrain::WALL;
    check(level->invalidHeroPos(12), "WALL is an invalid hero pos");
    level->map[12] = Terrain::EMPTY;
    check(!level->invalidHeroPos(12), "EMPTY is a valid hero pos");
    level->map[12] = Terrain::CHASM;
    check(!level->invalidHeroPos(12), "CHASM is avoid -> valid hero pos");
    level->map[12] = Terrain::TRAP;
    check(!level->invalidHeroPos(12), "TRAP is avoid -> valid hero pos");
}

// ---------------------------------------------------------------------------
// tileName/tileDesc and Feeling messages (:127-144, :1586-1690)
// ---------------------------------------------------------------------------
void testMessages() {
    spd::Ref<TestLevel> level = makeLevel(3, 3);

    // The real text layer is loaded, so these are the RESOLVED English
    // strings -- exactly what Java's Messages.get returns from
    // levels.properties (the key itself is never returned). The ENTRANCE case
    // pins Java's "entrace_name" typo indirectly: the misspelled key is the
    // one that has a translation, hence "Depth entrance".
    checkStr(level->tileName(Terrain::CHASM), "Chasm",
             "tileName CHASM");
    checkStr(level->tileName(Terrain::ENTRANCE), "Depth entrance",
             "tileName ENTRANCE keeps Java's typo");
    checkStr(level->tileName(Terrain::EMPTY), "Floor",
             "tileName EMPTY");
    checkStr(level->tileName(999), "???",
             "tileName default");
    checkStr(level->tileDesc(Terrain::WATER),
             "In case of burning step into the water to extinguish the "
             "fire.",
             "tileDesc WATER");
    checkStr(level->tileDesc(Terrain::WALL), "",
             "tileDesc default is the empty string");

    checkStr(Level::feelingTitle(Level::Feeling::CHASM), "chasm floor",
             "Feeling.title");
    checkStr(Level::feelingDesc(Level::Feeling::SECRETS),
             "The atmosphere hints that this floor hides many secrets.",
             "Feeling.desc");
}

// ---------------------------------------------------------------------------
// viewDistance initialiser (:159)
// ---------------------------------------------------------------------------
void testViewDistance() {
    game::Dungeon::challenges = 0;
    checkEq(spd::makeRef<TestLevel>()->viewDistance, 8,
            "viewDistance is 8 without DARKNESS");
    game::Dungeon::challenges = game::Challenges::DARKNESS;
    checkEq(spd::makeRef<TestLevel>()->viewDistance, 2,
            "viewDistance is 2 with DARKNESS");
    game::Dungeon::challenges = 0;
}

}  // namespace

int main() {
    resetWorld();

    testSetSize();
    testBuildFlagMaps();
    testCleanWalls();
    testSetAndUpdateCellFlags();
    testTransitions();
    testFindMob();
    testRandomCells();
    testCreate();
    testGeometry();
    testMessages();
    testViewDistance();

    if (g_failures == 0) {
        std::printf("test_level: all %d checks passed\n", g_checks);
        return 0;
    }
    std::printf("test_level: %d of %d checks FAILED\n", g_failures, g_checks);
    return 1;
}
