// Parity test: C++ com.shatteredpixel.shatteredpixeldungeon.levels.Terrain
// against the real Java Terrain.java, on a golden table generated from the
// UNMODIFIED upstream source.
//
// WHAT THIS PINS:
//
//  1. The full 256-entry flags[] table, entry by entry, against
//     tests/levels/terrain_golden.txt (produced by tests/levels/java/
//     GenTerrainTable.java, which reflects over the real Terrain class).
//     An off-by-one in the static initialiser or a dropped alias assignment
//     fails here.
//  2. The eight flag BIT values (PASSABLE..PIT) against the Java constants.
//  3. The serialized id order: the 40 named ids are exactly 0..39, written
//     out by hand in ordinal order. The golden carries the same mapping, but
//     this table is deliberately independent of it -- a Java renumbering and
//     a C++ typo both fail.
//  4. discover() for every id 0..255 against Java, plus the two revealing
//     cases and idempotence explicitly.
//  5. A few semantic spot checks that a table full of zeroes could not
//     catch: passable floor, solid wall, chasm is a non-passable pit,
//     water is liquid, secret door is a wall plus SECRET, and every alias
//     (ENTRANCE_SP, HERO_LKD_DR, FURROWED_GRASS, ...) stays an alias.
//
// The golden is read from argv[1] if given, else tests/levels/
// terrain_golden.txt relative to the working directory (ctest runs at the
// repo root), else SPD_SOURCE_DIR.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <array>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <map>
#include <sstream>
#include <string>

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"

namespace {

namespace levels = spd::game::com::shatteredpixel::shatteredpixeldungeon::levels;
using levels::Terrain;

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

// --- the explicit ordinal pin -------------------------------------------
// Index = the id serialized in saves. Hand-written in ordinal order; it must
// not be derived from the golden, or it would agree with any mistake the
// generator makes.
struct NamedTerrain {
    const char* name;
    int32_t id;
};

const NamedTerrain kNamed[] = {
    {"CHASM", Terrain::CHASM},
    {"EMPTY", Terrain::EMPTY},
    {"GRASS", Terrain::GRASS},
    {"EMPTY_WELL", Terrain::EMPTY_WELL},
    {"WALL", Terrain::WALL},
    {"DOOR", Terrain::DOOR},
    {"OPEN_DOOR", Terrain::OPEN_DOOR},
    {"ENTRANCE", Terrain::ENTRANCE},
    {"EXIT", Terrain::EXIT},
    {"EMBERS", Terrain::EMBERS},
    {"LOCKED_DOOR", Terrain::LOCKED_DOOR},
    {"PEDESTAL", Terrain::PEDESTAL},
    {"WALL_DECO", Terrain::WALL_DECO},
    {"BARRICADE", Terrain::BARRICADE},
    {"EMPTY_SP", Terrain::EMPTY_SP},
    {"HIGH_GRASS", Terrain::HIGH_GRASS},
    {"SECRET_DOOR", Terrain::SECRET_DOOR},
    {"SECRET_TRAP", Terrain::SECRET_TRAP},
    {"TRAP", Terrain::TRAP},
    {"INACTIVE_TRAP", Terrain::INACTIVE_TRAP},
    {"EMPTY_DECO", Terrain::EMPTY_DECO},
    {"LOCKED_EXIT", Terrain::LOCKED_EXIT},
    {"UNLOCKED_EXIT", Terrain::UNLOCKED_EXIT},
    {"CUSTOM_DECO", Terrain::CUSTOM_DECO},
    {"WELL", Terrain::WELL},
    {"STATUE", Terrain::STATUE},
    {"STATUE_SP", Terrain::STATUE_SP},
    {"BOOKSHELF", Terrain::BOOKSHELF},
    {"ALCHEMY", Terrain::ALCHEMY},
    {"WATER", Terrain::WATER},
    {"FURROWED_GRASS", Terrain::FURROWED_GRASS},
    {"CRYSTAL_DOOR", Terrain::CRYSTAL_DOOR},
    {"CUSTOM_DECO_EMPTY", Terrain::CUSTOM_DECO_EMPTY},
    {"REGION_DECO", Terrain::REGION_DECO},
    {"REGION_DECO_ALT", Terrain::REGION_DECO_ALT},
    {"MINE_CRYSTAL", Terrain::MINE_CRYSTAL},
    {"MINE_BOULDER", Terrain::MINE_BOULDER},
    {"ENTRANCE_SP", Terrain::ENTRANCE_SP},
    {"HERO_LKD_DR", Terrain::HERO_LKD_DR},
    {"CUSTOM_DECO_WTR", Terrain::CUSTOM_DECO_WTR},
};

constexpr int kNumNamed = static_cast<int>(sizeof(kNamed) / sizeof(kNamed[0]));

// --- golden ------------------------------------------------------------
struct Golden {
    std::map<std::string, int32_t> bits;
    std::array<int32_t, 256> flags{};
    std::array<std::string, 256> names;
    std::array<int32_t, 256> discover{};
    std::array<bool, 256> haveFlags{};
    std::array<bool, 256> haveDiscover{};

    Golden() {
        for (auto& n : names) n = "-";
    }
};

bool loadGolden(const char* path, Golden& g) {
    std::ifstream in(path);
    if (!in) return false;
    std::string line;
    int lineNo = 0;
    bool ok = true;
    while (std::getline(in, line)) {
        ++lineNo;
        if (!line.empty() && line[line.size() - 1] == '\r') line.pop_back();
        if (line.empty() || line[0] == '#') continue;
        std::istringstream ss(line);
        std::string kind;
        ss >> kind;
        if (kind == "BITS") {
            std::string name;
            int32_t v = 0;
            ss >> name >> v;
            g.bits[name] = v;
        } else if (kind == "TERRAIN") {
            int i = -1, v = 0;
            std::string name;
            ss >> i >> v >> name;
            if (i < 0 || i >= 256 || !ss) {
                std::fprintf(stderr, "bad TERRAIN line %d\n", lineNo);
                ok = false;
                continue;
            }
            g.flags[i] = v;
            g.names[i] = name;
            g.haveFlags[i] = true;
        } else if (kind == "DISCOVER") {
            int from = -1, to = 0;
            ss >> from >> to;
            if (from < 0 || from >= 256 || !ss) {
                std::fprintf(stderr, "bad DISCOVER line %d\n", lineNo);
                ok = false;
                continue;
            }
            g.discover[from] = to;
            g.haveDiscover[from] = true;
        } else {
            std::fprintf(stderr, "unknown golden record '%s' at line %d\n",
                         kind.c_str(), lineNo);
            ok = false;
        }
    }
    return ok;
}

}  // namespace

int main(int argc, char** argv) {
    std::string path =
        (argc > 1) ? argv[1] : "tests/levels/terrain_golden.txt";
    Golden golden;
    bool loaded = loadGolden(path.c_str(), golden);
    if (!loaded) {
        path = std::string(SPD_SOURCE_DIR) +
               "/tests/levels/terrain_golden.txt";
        loaded = loadGolden(path.c_str(), golden);
    }
    if (!loaded) {
        std::printf("FAIL cannot open/parse terrain golden file\n");
        return 1;
    }

    // ------------------------------------------------------------------
    // 1. Flag bit values.
    // ------------------------------------------------------------------
    checkEq(Terrain::PASSABLE, golden.bits["PASSABLE"], "PASSABLE bit");
    checkEq(Terrain::LOS_BLOCKING, golden.bits["LOS_BLOCKING"],
            "LOS_BLOCKING bit");
    checkEq(Terrain::FLAMABLE, golden.bits["FLAMABLE"], "FLAMABLE bit");
    checkEq(Terrain::SECRET, golden.bits["SECRET"], "SECRET bit");
    checkEq(Terrain::SOLID, golden.bits["SOLID"], "SOLID bit");
    checkEq(Terrain::AVOID, golden.bits["AVOID"], "AVOID bit");
    checkEq(Terrain::LIQUID, golden.bits["LIQUID"], "LIQUID bit");
    checkEq(Terrain::PIT, golden.bits["PIT"], "PIT bit");
    // and the exact Java bit layout, independent of the golden:
    checkEq(Terrain::PASSABLE, 0x01, "PASSABLE is 0x01");
    checkEq(Terrain::LOS_BLOCKING, 0x02, "LOS_BLOCKING is 0x02");
    checkEq(Terrain::FLAMABLE, 0x04, "FLAMABLE is 0x04");
    checkEq(Terrain::SECRET, 0x08, "SECRET is 0x08");
    checkEq(Terrain::SOLID, 0x10, "SOLID is 0x10");
    checkEq(Terrain::AVOID, 0x20, "AVOID is 0x20");
    checkEq(Terrain::LIQUID, 0x40, "LIQUID is 0x40");
    checkEq(Terrain::PIT, 0x80, "PIT is 0x80");

    // ------------------------------------------------------------------
    // 2. The whole 256-entry table against Java.
    // ------------------------------------------------------------------
    checkEq(static_cast<long long>(Terrain::flags.size()), 256,
            "flags has 256 entries");
    for (int i = 0; i < 256; i++) {
        ++g_checks;
        if (!golden.haveFlags[i]) {
            std::fprintf(stderr, "FAIL: golden has no TERRAIN line for %d\n", i);
            ++g_failures;
        } else if (Terrain::flags[i] != golden.flags[i]) {
            std::fprintf(stderr,
                         "FAIL: flags[%d (%s)] got %d, Java has %d\n", i,
                         golden.names[i].c_str(),
                         static_cast<int>(Terrain::flags[i]),
                         static_cast<int>(golden.flags[i]));
            ++g_failures;
        }
    }

    // ------------------------------------------------------------------
    // 3. Serialized order: the 40 named ids are exactly 0..39, and the
    //    golden agrees on every name.
    // ------------------------------------------------------------------
    checkEq(kNumNamed, 40, "there are 40 named terrain ids");
    for (int i = 0; i < kNumNamed; i++) {
        checkEq(kNamed[i].id, i, kNamed[i].name);
        check(golden.names[i] == kNamed[i].name,
              "golden name at the pinned ordinal");
    }
    // Every non-zero flags entry is a named id, and no id >= 40 has a name.
    for (int i = 0; i < 256; i++) {
        const bool named = golden.names[i] != "-";
        checkEq(named ? 1 : 0, i < kNumNamed ? 1 : 0,
                "named ids are exactly 0..39");
        if (Terrain::flags[i] != 0) {
            check(named, "every non-zero flags entry has a name");
        }
    }

    // ------------------------------------------------------------------
    // 4. discover() against Java for every id, plus the interesting cases.
    // ------------------------------------------------------------------
    for (int i = 0; i < 256; i++) {
        ++g_checks;
        if (!golden.haveDiscover[i]) {
            std::fprintf(stderr, "FAIL: golden has no DISCOVER line for %d\n", i);
            ++g_failures;
        } else if (Terrain::discover(i) != golden.discover[i]) {
            std::fprintf(stderr, "FAIL: discover(%d) got %d, Java has %d\n", i,
                         static_cast<int>(Terrain::discover(i)),
                         static_cast<int>(golden.discover[i]));
            ++g_failures;
        }
    }
    checkEq(Terrain::discover(Terrain::SECRET_DOOR), Terrain::DOOR,
            "discover(SECRET_DOOR) == DOOR");
    checkEq(Terrain::discover(Terrain::SECRET_TRAP), Terrain::TRAP,
            "discover(SECRET_TRAP) == TRAP");
    checkEq(Terrain::discover(Terrain::DOOR), Terrain::DOOR,
            "discover(DOOR) is DOOR (default branch)");
    checkEq(Terrain::discover(Terrain::EMPTY), Terrain::EMPTY,
            "discover(EMPTY) is EMPTY (default branch)");
    for (int i = 0; i < 256; i++) {
        checkEq(Terrain::discover(Terrain::discover(i)),
                Terrain::discover(i), "discover is idempotent");
    }
    check(Terrain::discover(Terrain::SECRET_DOOR) != Terrain::SECRET_DOOR,
          "discover actually reveals the secret door");
    check(Terrain::discover(Terrain::SECRET_TRAP) != Terrain::SECRET_TRAP,
          "discover actually reveals the secret trap");

    // ------------------------------------------------------------------
    // 5. Semantic spot checks.
    // ------------------------------------------------------------------
    check((Terrain::flags[Terrain::EMPTY] & Terrain::PASSABLE) != 0,
          "EMPTY is passable");
    checkEq(Terrain::flags[Terrain::EMPTY], Terrain::PASSABLE,
            "EMPTY is exactly PASSABLE");
    check((Terrain::flags[Terrain::CHASM] & Terrain::PASSABLE) == 0,
          "CHASM is not passable");
    checkEq(Terrain::flags[Terrain::CHASM], Terrain::AVOID | Terrain::PIT,
            "CHASM is AVOID|PIT");
    check((Terrain::flags[Terrain::WALL] & Terrain::LOS_BLOCKING) != 0,
          "WALL blocks LOS");
    check((Terrain::flags[Terrain::WALL] & Terrain::PASSABLE) == 0,
          "WALL is not passable");
    checkEq(Terrain::flags[Terrain::WALL],
            Terrain::LOS_BLOCKING | Terrain::SOLID, "WALL is LOS_BLOCKING|SOLID");
    checkEq(Terrain::flags[Terrain::DOOR],
            Terrain::PASSABLE | Terrain::LOS_BLOCKING | Terrain::FLAMABLE |
                Terrain::SOLID,
            "DOOR is PASSABLE|LOS_BLOCKING|FLAMABLE|SOLID");
    checkEq(Terrain::flags[Terrain::OPEN_DOOR],
            Terrain::PASSABLE | Terrain::FLAMABLE,
            "OPEN_DOOR is PASSABLE|FLAMABLE");
    check((Terrain::flags[Terrain::WATER] & Terrain::LIQUID) != 0,
          "WATER is liquid");
    check((Terrain::flags[Terrain::WATER] & Terrain::PASSABLE) != 0,
          "WATER is passable");
    check((Terrain::flags[Terrain::HIGH_GRASS] & Terrain::LOS_BLOCKING) != 0,
          "HIGH_GRASS blocks LOS");
    check((Terrain::flags[Terrain::HIGH_GRASS] & Terrain::PASSABLE) != 0,
          "HIGH_GRASS is passable");
    check((Terrain::flags[Terrain::SECRET_DOOR] & Terrain::SECRET) != 0,
          "SECRET_DOOR has SECRET");
    checkEq(Terrain::flags[Terrain::SECRET_DOOR],
            Terrain::flags[Terrain::WALL] | Terrain::SECRET,
            "SECRET_DOOR is WALL|SECRET");
    checkEq(Terrain::flags[Terrain::SECRET_TRAP],
            Terrain::flags[Terrain::EMPTY] | Terrain::SECRET,
            "SECRET_TRAP is EMPTY|SECRET");
    check((Terrain::flags[Terrain::TRAP] & Terrain::PASSABLE) == 0,
          "TRAP is not passable");
    checkEq(Terrain::flags[Terrain::TRAP], Terrain::AVOID, "TRAP is AVOID");

    // Aliases: Java copies the source entry, so the two ids must stay equal.
    checkEq(Terrain::flags[Terrain::ENTRANCE_SP],
            Terrain::flags[Terrain::ENTRANCE], "ENTRANCE_SP aliases ENTRANCE");
    checkEq(Terrain::flags[Terrain::HERO_LKD_DR],
            Terrain::flags[Terrain::LOCKED_DOOR],
            "HERO_LKD_DR aliases LOCKED_DOOR");
    checkEq(Terrain::flags[Terrain::FURROWED_GRASS],
            Terrain::flags[Terrain::HIGH_GRASS],
            "FURROWED_GRASS aliases HIGH_GRASS");
    checkEq(Terrain::flags[Terrain::EMPTY_SP], Terrain::flags[Terrain::EMPTY],
            "EMPTY_SP aliases EMPTY");
    checkEq(Terrain::flags[Terrain::EMPTY_DECO], Terrain::flags[Terrain::EMPTY],
            "EMPTY_DECO aliases EMPTY");
    checkEq(Terrain::flags[Terrain::INACTIVE_TRAP],
            Terrain::flags[Terrain::EMPTY], "INACTIVE_TRAP aliases EMPTY");
    checkEq(Terrain::flags[Terrain::CUSTOM_DECO_EMPTY],
            Terrain::flags[Terrain::EMPTY], "CUSTOM_DECO_EMPTY aliases EMPTY");
    checkEq(Terrain::flags[Terrain::WALL_DECO], Terrain::flags[Terrain::WALL],
            "WALL_DECO aliases WALL");
    checkEq(Terrain::flags[Terrain::BOOKSHELF],
            Terrain::flags[Terrain::BARRICADE], "BOOKSHELF aliases BARRICADE");
    checkEq(Terrain::flags[Terrain::STATUE_SP], Terrain::flags[Terrain::STATUE],
            "STATUE_SP aliases STATUE");
    checkEq(Terrain::flags[Terrain::REGION_DECO],
            Terrain::flags[Terrain::STATUE], "REGION_DECO aliases STATUE");
    checkEq(Terrain::flags[Terrain::REGION_DECO_ALT],
            Terrain::flags[Terrain::STATUE_SP],
            "REGION_DECO_ALT aliases STATUE_SP");

    // No id may carry a bit outside the eight Java flag bits.
    const int32_t allBits = Terrain::PASSABLE | Terrain::LOS_BLOCKING |
                            Terrain::FLAMABLE | Terrain::SECRET |
                            Terrain::SOLID | Terrain::AVOID | Terrain::LIQUID |
                            Terrain::PIT;
    for (int i = 0; i < 256; i++) {
        checkEq(Terrain::flags[i] & ~allBits, 0,
                "no flags outside the Java bit set");
    }

    if (g_failures == 0) {
        std::printf("test_terrain: all %d checks passed\n", g_checks);
        return 0;
    }
    std::printf("test_terrain: %d of %d checks FAILED\n", g_failures, g_checks);
    return 1;
}
