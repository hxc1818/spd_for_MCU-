// Bundle round-trip test for Level's save format, against a Java golden.
//
// WHAT THIS PINS
//   tests/dungeon/level_bundle_golden.json was written by the REAL
//   com.watabou.utils.Bundle + org.json from a program that mirrors
//   Level.storeInBundle() member for member (tests/dungeon/java/
//   GenLevelBundle.java; the collection members are empty, exactly like a
//   save whose containers hold only unported classes). This test:
//
//   1. loads the golden with spd::Bundle::read();
//   2. restores it into a Level and asserts the fields -- dimensions, map,
//      visited/mapped, locked, DARK feeling (and its viewDistance rounding),
//      the flag maps and discoverable rebuilt by restoreFromBundle();
//   3. re-stores that Level and compares EVERY member of the result with the
//      golden, member by member (canonical JSON per key, so org.json's
//      HashMap order is irrelevant but values and JSON types must match
//      exactly), and the member key sets.
//
//   It also round-trips a non-empty transitions list through the registry
//   (LevelTransition is ported; the Java golden keeps it empty because its
//   constructor needs a Level).
//
// The golden is read from argv[1] if given, else tests/dungeon/
// level_bundle_golden.json relative to the working directory, else
// SPD_SOURCE_DIR. No gtest: plain checks and a nonzero exit.

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

#include "TestLevel.h"
#include "compat/Bundle.h"
#include "compat/json.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/LevelTransition.h"

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace levels = game::levels;
namespace features = game::levels::features;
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

bool readFile(const char* path, std::string& out) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return false;
    out.assign(std::istreambuf_iterator<char>(in),
               std::istreambuf_iterator<char>());
    return true;
}

std::vector<std::string> sortedKeys(const spd::Bundle& b) {
    std::vector<std::string> keys = b.getKeys();
    std::sort(keys.begin(), keys.end());
    return keys;
}

}  // namespace

int main(int argc, char** argv) {
    std::string path = (argc > 1) ? argv[1]
                                 : "tests/dungeon/level_bundle_golden.json";
    std::string text;
    bool loaded = readFile(path.c_str(), text);
    if (!loaded) {
        path = std::string(SPD_SOURCE_DIR) +
               "/tests/dungeon/level_bundle_golden.json";
        loaded = readFile(path.c_str(), text);
    }
    if (!loaded) {
        std::printf("FAIL cannot open level bundle golden\n");
        return 1;
    }

    spd::Bundle golden;
    if (!spd::Bundle::read(text, golden)) {
        std::printf("FAIL cannot parse level bundle golden\n");
        return 1;
    }

    // ------------------------------------------------------------------
    // 1. Restore the Java golden and check the Level fields.
    // ------------------------------------------------------------------
    spd::Ref<TestLevel> level = spd::makeRef<TestLevel>();
    game::Dungeon::level = level;
    level->restoreFromBundle(golden);

    checkEq(level->version, 932, "version restored");
    checkEq(level->width(), 7, "width restored");
    checkEq(level->height(), 5, "height restored");
    checkEq(level->length(), 35, "length from setSize");
    check(level->locked, "locked restored");
    check(level->feeling == Level::Feeling::DARK, "feeling restored");
    // Constructor: 8 (no DARKNESS challenge in this binary), then DARK:
    // Math.round(5 * 8 / 8f) == 5.
    checkEq(level->viewDistance, 5, "DARK feeling shrinks viewDistance");
    checkEq(static_cast<long long>(level->discoverable.size()), 35,
            "restore rebuilt discoverable via cleanWalls");

    const std::vector<int> goldenMap = golden.getIntArray("map");
    checkEq(static_cast<long long>(level->map.size()),
            static_cast<long long>(goldenMap.size()), "map length");
    bool mapMatches = true;
    for (size_t i = 0; i < goldenMap.size() && i < level->map.size(); i++) {
        if (level->map[i] != goldenMap[i]) mapMatches = false;
    }
    check(mapMatches, "map values restored");

    const std::vector<bool> goldenVisited = golden.getBooleanArray("visited");
    bool visitedMatches = goldenVisited.size() == level->visited.size();
    for (size_t i = 0; visitedMatches && i < goldenVisited.size(); i++) {
        if ((level->visited[i] != 0) != goldenVisited[i]) visitedMatches = false;
    }
    check(visitedMatches, "visited restored");

    const std::vector<bool> goldenMapped = golden.getBooleanArray("mapped");
    bool mappedMatches = goldenMapped.size() == level->mapped.size();
    for (size_t i = 0; mappedMatches && i < goldenMapped.size(); i++) {
        if ((level->mapped[i] != 0) != goldenMapped[i]) mappedMatches = false;
    }
    check(mappedMatches, "mapped restored");

    // buildFlagMaps() ran inside restore: check every cell against Terrain.
    bool flagsMatch = true;
    for (int i = 0; flagsMatch && i < level->length(); i++) {
        const int32_t flags = Terrain::flags[static_cast<size_t>(level->map[i])];
        if ((level->passable[i] != 0) != ((flags & Terrain::PASSABLE) != 0) ||
            (level->losBlocking[i] != 0) !=
                ((flags & Terrain::LOS_BLOCKING) != 0) ||
            (level->solid[i] != 0) != ((flags & Terrain::SOLID) != 0) ||
            (level->avoid[i] != 0) != ((flags & Terrain::AVOID) != 0) ||
            (level->water[i] != 0) != ((flags & Terrain::LIQUID) != 0) ||
            (level->pit[i] != 0) != ((flags & Terrain::PIT) != 0)) {
            flagsMatch = false;
        }
    }
    check(flagsMatch, "restore rebuilt every flag array");

    // ------------------------------------------------------------------
    // 2. Re-store and compare every member with the Java golden.
    // ------------------------------------------------------------------
    spd::Bundle out;
    level->storeInBundle(out);

    const std::vector<std::string> gk = sortedKeys(golden);
    const std::vector<std::string> ok = sortedKeys(out);
    checkEq(static_cast<long long>(gk.size()), 19,
            "the golden has Java's 19 Level members");
    checkEq(static_cast<long long>(ok.size()),
            static_cast<long long>(gk.size()), "same member count");
    check(gk == ok, "same member key set");

    for (const std::string& key : gk) {
        spd::json::Value* gv = golden.jsonValue()->get(key);
        spd::json::Value* ov = out.jsonValue()->get(key);
        ++g_checks;
        if (gv == nullptr || ov == nullptr || gv->dump() != ov->dump()) {
            std::fprintf(stderr,
                         "FAIL member '%s': golden %s, port %s\n", key.c_str(),
                         gv ? gv->dump().c_str() : "(missing)",
                         ov ? ov->dump().c_str() : "(missing)");
            ++g_failures;
        }
    }

    // ------------------------------------------------------------------
    // 3. Non-empty transitions round-trip through the class registry.
    // ------------------------------------------------------------------
    check(std::strcmp(features::LevelTransition::JAVA_CLASS_NAME,
                      "com.shatteredpixel.shatteredpixeldungeon.levels.features."
                      "LevelTransition") == 0,
          "LevelTransition's Java name is the registry name");
    check(spd::findClass(features::LevelTransition::JAVA_CLASS_NAME) != nullptr,
          "LevelTransition is registered in the bundle class registry");
    check(std::strcmp(spd::makeRef<features::LevelTransition>()->javaClassName(),
                      features::LevelTransition::JAVA_CLASS_NAME) == 0,
          "javaClassName() agrees with JAVA_CLASS_NAME");

    spd::Ref<TestLevel> src = spd::makeRef<TestLevel>();
    src->setSize(5, 5);
    spd::Ref<features::LevelTransition> t =
        spd::makeRef<features::LevelTransition>(
            *src, 12, features::LevelTransition::Type::REGULAR_EXIT);
    t->set(1, 1, 3, 2);
    t->destDepth = 9;
    t->destBranch = 2;
    t->destType = features::LevelTransition::Type::BRANCH_ENTRANCE;
    src->transitions.add(t);

    spd::Bundle tb;
    src->storeInBundle(tb);
    spd::Ref<TestLevel> dst = spd::makeRef<TestLevel>();
    dst->restoreFromBundle(tb);

    checkEq(dst->transitions.size(), 1, "one transition restored");
    if (dst->transitions.size() == 1) {
        const spd::Ref<features::LevelTransition>& r = dst->transitions.get(0);
        checkEq(r->left, 1, "transition left");
        checkEq(r->top, 1, "transition top");
        checkEq(r->right, 3, "transition right");
        checkEq(r->bottom, 2, "transition bottom");
        checkEq(r->centerCell, 12, "transition center");
        check(r->type == features::LevelTransition::Type::REGULAR_EXIT,
              "transition type");
        checkEq(r->destDepth, 9, "transition destDepth");
        checkEq(r->destBranch, 2, "transition destBranch");
        check(r->destType ==
                  features::LevelTransition::Type::BRANCH_ENTRANCE,
              "transition destType");
    }

    game::Dungeon::level = nullptr;

    if (g_failures == 0) {
        std::printf("test_level_bundle: all %d checks passed\n", g_checks);
        return 0;
    }
    std::printf("test_level_bundle: %d of %d checks FAILED\n", g_failures,
                g_checks);
    return 1;
}
