// Fatal-path tests for Level's and Dungeon's loud stubs.
//
// WHY A SUBPROCESS
//   spd::throwJavaException() logs and aborts the process; there is no
//   catching it (an uncaught Java exception is a fatal bug in the port, not a
//   recoverable condition). A test that the abort HAPPENS cannot run
//   in-process: this binary re-executes itself as a child with the case name
//   as argv[1], the child walks into the fatal call, and the parent only
//   accepts "the child died" as a pass. A child that walks into the case and
//   somehow survives returns the sentinel 42, so "the fatal call is missing"
//   is distinguishable from "the child crashed as expected". (Same pattern as
//   tests/actors/test_actor_fatal.cpp.)
//
// WHAT IS FATAL ON PURPOSE
//   * Dungeon::newLevel(): every concrete Level subclass now has a C++ class
//     and a registry entry, so the factory itself is wired. Each case empties
//     the class registry first to pin the deterministic registry/table-drift
//     guard: a missing registration is never a game state. Real generation
//     still stops at the unported item/step stubs further in, but which one
//     fires is seed-dependent, so it is not pinned here.
//   * Dungeon::init: the setup is wired, but it still aborts at Hero::live()
//     (a loud stub in Hero.cpp).
//   * Dungeon::saveGame/loadGame/deleteGame/observe/switchLevel:
//     loud stubs naming Hero, items, scenes and the save stack. (Dungeon::preview
//     is ported now: the real preview(Info, Bundle) replaced the port-only
//     no-argument stub this case used to pin.)
//   * Level::activateTransition: a loud stub naming Trap; pressCell is a
//     partial port that still refuses on unported terrain/traps/plants (the
//     case steps on a trap). createMob is ported, so its case empties the
//     class registry to reach MobSpawner's loud missing-registration abort.
//     Level::drop is ported (wave40) and is a positive check now.
//   * Level::restoreFromBundle(): an old save version is Java's
//     RuntimeException("old save"); a heap element goes through the registry
//     and aborts naming com...items.Heap.

#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "TestLevel.h"
#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/LevelTransition.h"

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <unistd.h>
#endif

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace levels = game::levels;
namespace features = game::levels::features;

// -- the cases: each one MUST abort ------------------------------------------

void caseNewLevelSewer() {
    spd::clearClassRegistryForTest();
    game::Dungeon::depth = 1;
    game::Dungeon::branch = 0;
    game::Dungeon::newLevel();  // no registry entry: the NPE guard
}

void caseNewLevelLast() {
    spd::clearClassRegistryForTest();
    game::Dungeon::depth = 26;
    game::Dungeon::branch = 0;
    game::Dungeon::newLevel();  // no registry entry: the NPE guard
}

void caseNewLevelMining() {
    spd::clearClassRegistryForTest();
    game::Dungeon::depth = 11;
    game::Dungeon::branch = 1;
    game::Dungeon::newLevel();  // no registry entry: the NPE guard
}

void caseNewLevelDeadEnd() {
    spd::clearClassRegistryForTest();
    game::Dungeon::depth = 31;
    game::Dungeon::branch = 0;
    game::Dungeon::newLevel();  // no registry entry: the NPE guard
}

void caseDungeonInit() {
    game::Dungeon::init();
}

void caseDungeonSaveGame() {
    game::Dungeon::saveGame(1);
}

void caseDungeonLoadGame() {
    game::Dungeon::loadGame(1);
}

void caseDungeonDeleteGame() {
    game::Dungeon::deleteGame(1, true);
}

void caseDungeonObserve() {
    game::Dungeon::observe();
}

void caseSwitchLevel() {
    spd::Ref<testdungeon::TestLevel> level =
        spd::makeRef<testdungeon::TestLevel>();
    level->setSize(3, 3);
    for (int i = 0; i < 9; i++) level->map[static_cast<size_t>(i)] = levels::Terrain::EMPTY;
    level->buildFlagMaps();
    game::Dungeon::level = level;
    game::Dungeon::switchLevel(level, 4);  // aborts at hero.pos
}

void caseLevelCreateMob() {
    // createMob() is ported. With the registry emptied, MobSpawner's rotation
    // lookup is the loud IllegalStateException: a dropped registration is
    // never a game state (MobSpawner.cpp's classNamed policy).
    spd::clearClassRegistryForTest();
    spd::Ref<testdungeon::TestLevel> level =
        spd::makeRef<testdungeon::TestLevel>();
    level->createMob();
}

void caseLevelActivateTransition() {
    spd::Ref<testdungeon::TestLevel> level =
        spd::makeRef<testdungeon::TestLevel>();
    level->activateTransition(nullptr, nullptr);
}

void caseLevelPressCell() {
    spd::Ref<testdungeon::TestLevel> level =
        spd::makeRef<testdungeon::TestLevel>();
    level->setSize(3, 3);
    level->buildFlagMaps();
    // pressCell is now a partial port: a plain floor cell is a faithful no-op,
    // so this case has to step on something that still refuses. A trap cell
    // needs Trap::trigger (unported).
    level->map[4] = levels::Terrain::TRAP;
    level->pressCell(4);
}

void caseLevelOldSave() {
    spd::Bundle b;
    b.putInt("version", 849);  // < ShatteredPixelDungeon.v3_1_1 (850)
    b.putInt("width", 1);
    b.putInt("height", 1);
    testdungeon::TestLevel level;
    level.restoreFromBundle(b);
}

// A stand-in carrying a real unported class name: putCollection writes only
// __className, and restore then asks the registry for it.
class FakeHeap : public spd::Bundlable {
public:
    void restoreFromBundle(spd::Bundle&) override {}
    void storeInBundle(spd::Bundle&) const override {}
    const char* javaClassName() const override {
        return "com.shatteredpixel.shatteredpixeldungeon.items.Heap";
    }
};

void caseLevelHeapRestore() {
    spd::Bundle b;
    b.putInt("version", 932);
    b.putInt("width", 1);
    b.putInt("height", 1);
    b.putIntArray("map", std::vector<int>{levels::Terrain::EMPTY});
    FakeHeap heap;
    b.putCollection("heaps", std::vector<spd::Bundlable*>{&heap});
    testdungeon::TestLevel level;
    level.restoreFromBundle(b);  // registry stub aborts naming Heap
}

struct Case {
    const char* name;
    void (*fn)();
};

const Case kCases[] = {
    {"dungeon-newlevel-sewer", caseNewLevelSewer},
    {"dungeon-newlevel-last", caseNewLevelLast},
    {"dungeon-newlevel-mining", caseNewLevelMining},
    {"dungeon-newlevel-deadend", caseNewLevelDeadEnd},
    {"dungeon-init", caseDungeonInit},
    {"dungeon-savegame", caseDungeonSaveGame},
    {"dungeon-loadgame", caseDungeonLoadGame},
    {"dungeon-deletegame", caseDungeonDeleteGame},
    {"dungeon-observe", caseDungeonObserve},
    {"dungeon-switchlevel", caseSwitchLevel},
    {"level-createmob", caseLevelCreateMob},
    {"level-activatetransition", caseLevelActivateTransition},
    {"level-presscell", caseLevelPressCell},
    {"level-oldsave", caseLevelOldSave},
    {"level-heap-restore", caseLevelHeapRestore},
};

// -- positive checks for cases whose refusal closed --------------------------

// level-drop is no longer fatal: Level::drop is ported (wave40). Java's
// null-item branch returns a dummy heap that never enters the level.
int runPositiveChecks() {
    const spd::Ref<testdungeon::TestLevel> level =
        spd::makeRef<testdungeon::TestLevel>();
    level->setSize(3, 3);
    const auto dummy = level->drop(nullptr, 4);
    if (dummy == nullptr || level->heaps.get(4) != nullptr) {
        std::fprintf(
            stderr,
            "FAIL: Level::drop(null) is not Java's detached dummy heap\n");
        return 1;
    }
    return 0;
}

// -- re-exec plumbing --------------------------------------------------------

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
    for (const Case& c : kCases) {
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
    for (const Case& c : kCases) {
        // Quote the exe path: the build dir may contain spaces.
        std::string cmd = "\"" + exe + "\" " + c.name;
        int rc = std::system(cmd.c_str());
        bool died = rc != 0 && rc != kSurvived && rc != kBadCase;
        std::printf("  %-28s -> child exit %d (%s)\n", c.name, rc,
                    died ? "aborted as expected" : "DID NOT ABORT");
        if (!died) ++failures;
    }
    return failures == 0 ? 0 : 1;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc > 1) return runChild(argv[1]);

    std::string exe = selfExePath();
    if (exe.empty()) {
        std::fprintf(stderr, "FAIL: cannot locate this binary for re-exec\n");
        return 1;
    }
    const int positiveFailures = runPositiveChecks();
    const int fatalFailures = runParent(exe);
    return positiveFailures == 0 && fatalFailures == 0 ? 0 : 1;
}
