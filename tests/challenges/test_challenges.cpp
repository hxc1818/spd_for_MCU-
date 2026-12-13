// Unit/parity test for com.shatteredpixel.shatteredpixeldungeon.Challenges.
//
// WHAT THIS PINS:
//
//  1. The nine challenge bit values and MAX_VALUE/MAX_CHALS, written out
//     explicitly (not derived from the golden) AND compared with the golden
//     generated from the real Java Challenges.java.
//  2. NAME_IDS and MASKS: exact contents and ORDER. The order is the UI
//     order and is index-aligned between the two arrays; it is not ascending
//     bit order (champion_enemies/128 comes first).
//  3. activeChallenges(mask) for every mask 0..MAX_VALUE against the Java
//     golden, plus an independent popcount cross-check.
//  4. isChallenged(mask, challenge) consistency: the count of enabled
//     challenges for a mask equals activeChallenges(mask), and each
//     individual bit query matches the mask arithmetic.
//  5. The Dungeon.challenges seam: the no-arg activeChallenges(),
//     isChallenged(int) and isItemBlocked read the installed provider;
//     nullptr restores Java's initial value 0.
//  6. isItemBlocked's conjunction (NO_HERBALISM && item is a Dewdrop),
//     against Java running the same method with stub Item/Dewdrop classes.
//
// The golden is read from argv[1] if given, else tests/challenges/
// challenges_golden.txt relative to the working directory (ctest runs at the
// repo root), else SPD_SOURCE_DIR.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
using spdn::Challenges;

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

int popcount9(int32_t mask) {
    int c = 0;
    while (mask != 0) {
        mask &= mask - 1;
        ++c;
    }
    return c;
}

// --- the explicit table, written in Java's MASKS order ------------------
// Index-aligned with NAME_IDS. Hand-written on purpose: it must not be
// derived from the golden.
const char* const kExpectedNameIds[] = {
    "champion_enemies", "stronger_bosses", "no_food",   "no_armor",
    "no_healing",       "no_herbalism",    "swarm_intelligence",
    "darkness",         "no_scrolls",
};

const int32_t kExpectedMasks[] = {
    Challenges::CHAMPION_ENEMIES, Challenges::STRONGER_BOSSES,
    Challenges::NO_FOOD,         Challenges::NO_ARMOR,
    Challenges::NO_HEALING,      Challenges::NO_HERBALISM,
    Challenges::SWARM_INTELLIGENCE, Challenges::DARKNESS,
    Challenges::NO_SCROLLS,
};

constexpr int kNumChallenges = 9;

// --- golden ------------------------------------------------------------
struct Golden {
    int32_t maxValue = -1;
    int32_t maxChals = -1;
    std::vector<std::string> nameIds;
    std::vector<int32_t> masks;
    std::map<int32_t, int32_t> active;
    int32_t defaultMask = -1;
    int32_t activeDefault = -1;
    int32_t itemBlockedDewdrop = -1;
    int32_t itemBlockedItem = -1;
    int32_t herbalismMask = -1;
    int32_t itemBlockedDewdropHerbalism = -1;
    int32_t itemBlockedItemHerbalism = -1;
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
        if (kind == "MAX_VALUE") {
            ss >> g.maxValue;
        } else if (kind == "MAX_CHALS") {
            ss >> g.maxChals;
        } else if (kind == "NAME_IDS") {
            int n = 0;
            ss >> n;
            g.nameIds.assign(n, std::string());
            for (int i = 0; i < n; i++) ss >> g.nameIds[i];
        } else if (kind == "MASKS") {
            int n = 0;
            ss >> n;
            g.masks.assign(n, 0);
            for (int i = 0; i < n; i++) ss >> g.masks[i];
        } else if (kind == "ACTIVE") {
            int32_t mask = -1;
            int32_t count = -1;
            ss >> mask >> count;
            g.active[mask] = count;
        } else if (kind == "DEFAULT_MASK") {
            ss >> g.defaultMask;
        } else if (kind == "ACTIVE_DEFAULT") {
            ss >> g.activeDefault;
        } else if (kind == "ITEM_BLOCKED_DEWDROP") {
            ss >> g.itemBlockedDewdrop;
        } else if (kind == "ITEM_BLOCKED_ITEM") {
            ss >> g.itemBlockedItem;
        } else if (kind == "HERBALISM_MASK") {
            ss >> g.herbalismMask;
        } else if (kind == "ITEM_BLOCKED_DEWDROP_HERBALISM") {
            ss >> g.itemBlockedDewdropHerbalism;
        } else if (kind == "ITEM_BLOCKED_ITEM_HERBALISM") {
            ss >> g.itemBlockedItemHerbalism;
        } else {
            std::fprintf(stderr, "unknown golden record '%s' at line %d\n",
                         kind.c_str(), lineNo);
            ok = false;
        }
        if (ss.fail()) {
            std::fprintf(stderr, "bad golden line %d: %s\n", lineNo,
                         line.c_str());
            ok = false;
        }
    }
    return ok;
}

// --- Dungeon.challenges seam -------------------------------------------
int32_t g_seamMask = 0;

int32_t seamChallenges() {
    return g_seamMask;
}

}  // namespace

int main(int argc, char** argv) {
    std::string path =
        (argc > 1) ? argv[1] : "tests/challenges/challenges_golden.txt";
    Golden golden;
    bool loaded = loadGolden(path.c_str(), golden);
    if (!loaded) {
        path = std::string(SPD_SOURCE_DIR) +
               "/tests/challenges/challenges_golden.txt";
        loaded = loadGolden(path.c_str(), golden);
    }
    if (!loaded) {
        std::printf("FAIL cannot open/parse challenges golden file\n");
        return 1;
    }

    // ------------------------------------------------------------------
    // 1. Bit values: explicit, then against Java.
    // ------------------------------------------------------------------
    checkEq(Challenges::NO_FOOD, 1, "NO_FOOD is 1");
    checkEq(Challenges::NO_ARMOR, 2, "NO_ARMOR is 2");
    checkEq(Challenges::NO_HEALING, 4, "NO_HEALING is 4");
    checkEq(Challenges::NO_HERBALISM, 8, "NO_HERBALISM is 8");
    checkEq(Challenges::SWARM_INTELLIGENCE, 16, "SWARM_INTELLIGENCE is 16");
    checkEq(Challenges::DARKNESS, 32, "DARKNESS is 32");
    checkEq(Challenges::NO_SCROLLS, 64, "NO_SCROLLS is 64");
    checkEq(Challenges::CHAMPION_ENEMIES, 128, "CHAMPION_ENEMIES is 128");
    checkEq(Challenges::STRONGER_BOSSES, 256, "STRONGER_BOSSES is 256");
    checkEq(Challenges::MAX_VALUE, 511, "MAX_VALUE is 511");
    checkEq(Challenges::MAX_CHALS, 9, "MAX_CHALS is 9");

    checkEq(Challenges::MAX_VALUE, golden.maxValue, "MAX_VALUE matches Java");
    checkEq(Challenges::MAX_CHALS, golden.maxChals, "MAX_CHALS matches Java");

    // ------------------------------------------------------------------
    // 2. NAME_IDS and MASKS: contents and order.
    // ------------------------------------------------------------------
    checkEq(static_cast<long long>(Challenges::NAME_IDS.size()), kNumChallenges,
            "NAME_IDS has 9 entries");
    checkEq(static_cast<long long>(Challenges::MASKS.size()), kNumChallenges,
            "MASKS has 9 entries");
    checkEq(Challenges::MAX_CHALS,
            static_cast<int32_t>(Challenges::MASKS.size()),
            "MAX_CHALS == MASKS.length");
    checkEq(static_cast<long long>(golden.nameIds.size()), kNumChallenges,
            "golden NAME_IDS has 9 entries");
    checkEq(static_cast<long long>(golden.masks.size()), kNumChallenges,
            "golden MASKS has 9 entries");

    int32_t unionMask = 0;
    for (int i = 0; i < kNumChallenges; i++) {
        check(std::strcmp(Challenges::NAME_IDS[i], kExpectedNameIds[i]) == 0,
              "NAME_IDS order");
        check(Challenges::NAME_IDS[i] == golden.nameIds[i],
              "NAME_IDS matches Java");
        checkEq(Challenges::MASKS[i], kExpectedMasks[i], "MASKS order");
        checkEq(Challenges::MASKS[i], golden.masks[i], "MASKS matches Java");
        // one distinct bit per entry
        checkEq(popcount9(Challenges::MASKS[i]), 1, "each MASKS entry one bit");
        checkEq(unionMask & Challenges::MASKS[i], 0, "MASKS bits are distinct");
        unionMask |= Challenges::MASKS[i];
    }
    checkEq(unionMask, Challenges::MAX_VALUE,
            "the nine MASKS cover exactly MAX_VALUE");
    for (int i = 0; i < kNumChallenges; i++) {
        for (int j = i + 1; j < kNumChallenges; j++) {
            check(Challenges::MASKS[i] != Challenges::MASKS[j],
                  "no duplicate challenge");
        }
    }

    // ------------------------------------------------------------------
    // 3. activeChallenges(mask) for every representable mask.
    // ------------------------------------------------------------------
    for (int32_t mask = 0; mask <= Challenges::MAX_VALUE; mask++) {
        ++g_checks;
        auto it = golden.active.find(mask);
        if (it == golden.active.end()) {
            std::fprintf(stderr, "FAIL: golden has no ACTIVE line for %d\n",
                         static_cast<int>(mask));
            ++g_failures;
        } else if (Challenges::activeChallenges(mask) != it->second) {
            std::fprintf(stderr, "FAIL: activeChallenges(%d) got %d, Java has %d\n",
                         static_cast<int>(mask),
                         static_cast<int>(Challenges::activeChallenges(mask)),
                         static_cast<int>(it->second));
            ++g_failures;
        }
        checkEq(Challenges::activeChallenges(mask), popcount9(mask),
                "activeChallenges == popcount (MASKS covers every bit once)");
    }

    // Out-of-range bits are ignored, exactly like the Java loop.
    checkEq(Challenges::activeChallenges(0x7FFFFFFF),
            popcount9(Challenges::MAX_VALUE),
            "activeChallenges ignores bits above MAX_VALUE");

    // ------------------------------------------------------------------
    // 4. Enabled/disabled queries agree with the mask and with the count.
    // ------------------------------------------------------------------
    for (int32_t mask = 0; mask <= Challenges::MAX_VALUE; mask++) {
        int enabled = 0;
        for (int i = 0; i < kNumChallenges; i++) {
            const bool on = Challenges::isChallenged(mask, kExpectedMasks[i]);
            checkEq(on ? 1 : 0, (mask & kExpectedMasks[i]) != 0 ? 1 : 0,
                    "isChallenged is mask arithmetic");
            if (on) ++enabled;
        }
        checkEq(enabled, Challenges::activeChallenges(mask),
                "enabled count == activeChallenges");
        checkEq(enabled, golden.active[mask],
                "enabled count matches Java golden");
    }
    for (int i = 0; i < kNumChallenges; i++) {
        check(Challenges::isChallenged(kExpectedMasks[i], kExpectedMasks[i]),
              "a challenge is enabled by its own bit");
        check(!Challenges::isChallenged(0, kExpectedMasks[i]),
              "mask 0 enables nothing");
        for (int j = 0; j < kNumChallenges; j++) {
            if (i == j) continue;
            check(!Challenges::isChallenged(kExpectedMasks[j],
                                            kExpectedMasks[i]),
                  "one challenge bit does not enable another");
        }
    }

    // ------------------------------------------------------------------
    // 5. The Dungeon.challenges seam.
    // ------------------------------------------------------------------
    // Java's initial value: Dungeon.challenges == 0.
    checkEq(Challenges::activeChallenges(), 0, "default activeChallenges is 0");
    check(!Challenges::isChallenged(Challenges::NO_FOOD),
          "default isChallenged is false");
    check(!Challenges::isItemBlocked(true),
          "default isItemBlocked(dew) is false");
    check(!Challenges::isItemBlocked(false),
          "default isItemBlocked(item) is false");

    g_seamMask = golden.defaultMask;
    Challenges::setChallengesProvider(&seamChallenges);
    checkEq(Challenges::activeChallenges(), golden.activeDefault,
            "activeChallenges() reads the seam");
    checkEq(Challenges::activeChallenges(), Challenges::activeChallenges(g_seamMask),
            "activeChallenges() == activeChallenges(seam mask)");
    checkEq(Challenges::isItemBlocked(true) ? 1 : 0, golden.itemBlockedDewdrop,
            "isItemBlocked(dew) matches Java");
    checkEq(Challenges::isItemBlocked(false) ? 1 : 0, golden.itemBlockedItem,
            "isItemBlocked(item) matches Java");
    checkEq(Challenges::isItemBlocked(true) ? 1 : 0,
            Challenges::isChallenged(g_seamMask, Challenges::NO_HERBALISM) ? 1 : 0,
            "isItemBlocked(dew) == NO_HERBALISM && dew");

    g_seamMask = golden.herbalismMask;
    checkEq(Challenges::activeChallenges(), 1,
            "herbalism-only mask has one active challenge");
    checkEq(Challenges::isItemBlocked(true) ? 1 : 0,
            golden.itemBlockedDewdropHerbalism,
            "with NO_HERBALISM isItemBlocked(dew) matches Java");
    checkEq(Challenges::isItemBlocked(false) ? 1 : 0,
            golden.itemBlockedItemHerbalism,
            "with NO_HERBALISM isItemBlocked(item) matches Java");
    check(Challenges::isChallenged(Challenges::NO_HERBALISM),
          "isChallenged(NO_HERBALISM) reads the seam");
    check(!Challenges::isChallenged(Challenges::DARKNESS),
          "isChallenged(DARKNESS) is false with only herbalism set");

    Challenges::setChallengesProvider(nullptr);
    checkEq(Challenges::activeChallenges(), 0,
            "nullptr restores the default provider (0)");
    check(!Challenges::isItemBlocked(true),
          "nullptr provider makes isItemBlocked(dew) false again");

    if (g_failures == 0) {
        std::printf("test_challenges: all %d checks passed\n", g_checks);
        return 0;
    }
    std::printf("test_challenges: %d of %d checks FAILED\n", g_failures,
                g_checks);
    return 1;
}
