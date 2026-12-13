// Unit tests for com.shatteredpixel.shatteredpixeldungeon.Statistics.
//
// WHAT THIS PINS, and why each section would fail if someone "improved" the
// port:
//
//  1. Java's class-load defaults, BEFORE the first reset(): every field is
//     0/false -- including winMultiplier/chalMultiplier, which are 0f until
//     reset() assigns 1. Storing 1 in the static initialiser instead of 0 is
//     the classic "looks equivalent, loads different" bug, so the fresh
//     process state is pinned first, before any reset() runs.
//  2. reset(): zeroes the run state, sets the multipliers to 1, reads the
//     GamesInProgress.randomizedClass seam (default false), and -- the Java
//     quirk -- does NOT touch completedWithNoKilling, which is only ever set
//     on victory.
//  3. The save format, key by key, INCLUDING the Java typos that are part
//     of the format and would break old saves if "fixed":
//     "potionsCooked" (itemsCrafted), "priranhas" (piranhasKilled),
//     "thrownAssists" (thrownAttacks), "qualifiedForRandomVictory"
//     (qualifiedForRandomVictoryBadge), "won" (gameWon), and the
//     flr_expl_1..flr_expl_25 range (a floor-26 entry is dropped by the
//     format, exactly like Java's `for (int i = 1; i < 26; i++)`).
//  4. SparseArray iteration is ascending, like libGDX's IntMap for the keys
//     the game stores -- Dungeon walks floorsExplored.keyArray(), so the
//     order is part of the data.
//  5. A full store/restore round-trip: every field survives, Class identity
//     round-trips through the registry (pointer identity is Java's Class
//     identity), and the save never carries completedWithNoKilling.
//  6. Missing-key fallbacks, which are Java's opt* semantics: an empty
//     bundle restores the zero state, rebinds boss/quest scores to fresh
//     int[5]s, and CLEARS itemTypesDiscovered (the else branch, Java
//     :229-231). A 3-entry boss_scores rebinds the vector to length 3 --
//     Java reassigns the array reference (Statistics.java:243), so a fixed
//     std::array would have silently truncated.
//
// Statistics::preview() is a fatal stub (GamesInProgress.Info is not
// ported); it aborts and is covered by test_statistics_fatal.cpp.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_map.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"

namespace {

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

// Registry fixtures: Class identity in the save format is registry identity,
// so the discovered-types set needs two real registered classes.
class ItemA : public spd::Bundlable {
public:
    void restoreFromBundle(spd::Bundle&) override {}
    void storeInBundle(spd::Bundle&) const override {}
    const char* javaClassName() const override {
        return "com.teststatistics.ItemA";
    }
};

class ItemB : public spd::Bundlable {
public:
    void restoreFromBundle(spd::Bundle&) override {}
    void storeInBundle(spd::Bundle&) const override {}
    const char* javaClassName() const override {
        return "com.teststatistics.ItemB";
    }
};

const bool kItemARegistered =
    SPD_REGISTER_CLASS("com.teststatistics.ItemA", ItemA);
const bool kItemBRegistered =
    SPD_REGISTER_CLASS("com.teststatistics.ItemB", ItemB);

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
using spdn::Statistics;

bool randomizedClassYes() { return true; }

}  // namespace

int main() {
    // ------------------------------------------------------------------
    // 1. Java's defaults, before anything has run. First section on
    //    purpose: a later reset() would mask an initialiser bug.
    // ------------------------------------------------------------------
    checkEq(Statistics::goldCollected, 0, "default goldCollected");
    checkEq(Statistics::deepestFloor, 0, "default deepestFloor");
    checkEq(Statistics::highestAscent, 0, "default highestAscent");
    checkEq(Statistics::enemiesSlain, 0, "default enemiesSlain");
    checkEq(Statistics::foodEaten, 0, "default foodEaten");
    checkEq(Statistics::itemsCrafted, 0, "default itemsCrafted");
    checkEq(Statistics::piranhasKilled, 0, "default piranhasKilled");
    checkEq(Statistics::hazardAssistedKills, 0, "default hazardAssistedKills");
    checkEq(Statistics::ankhsUsed, 0, "default ankhsUsed");
    check(Statistics::itemTypesDiscovered.isEmpty(),
          "default itemTypesDiscovered is empty");
    checkEq(Statistics::progressScore, 0, "default progressScore");
    checkEq(Statistics::heldItemValue, 0, "default heldItemValue");
    checkEq(Statistics::treasureScore, 0, "default treasureScore");
    checkEq(Statistics::floorsExplored.size, 0, "default floorsExplored");
    checkEq(Statistics::exploreScore, 0, "default exploreScore");
    checkEq(Statistics::bossScores.size(), 5, "default bossScores is int[5]");
    checkEq(Statistics::bossScores[4], 0, "default bossScores zero-filled");
    checkEq(Statistics::totalBossScore, 0, "default totalBossScore");
    checkEq(Statistics::questScores.size(), 5, "default questScores is int[5]");
    checkEq(Statistics::totalQuestScore, 0, "default totalQuestScore");
    check(Statistics::winMultiplier == 0.0f,
          "winMultiplier is 0f BEFORE the first reset() (Java field default)");
    check(Statistics::chalMultiplier == 0.0f,
          "chalMultiplier is 0f BEFORE the first reset()");
    checkEq(Statistics::totalScore, 0, "default totalScore");
    checkEq(Statistics::upgradesUsed, 0, "default upgradesUsed");
    checkEq(Statistics::sneakAttacks, 0, "default sneakAttacks");
    checkEq(Statistics::thrownAttacks, 0, "default thrownAttacks");
    checkEq(Statistics::spawnersAlive, 0, "default spawnersAlive");
    check(Statistics::duration == 0.0f, "default duration");
    check(!Statistics::qualifiedForNoKilling,
          "default qualifiedForNoKilling");
    check(!Statistics::completedWithNoKilling,
          "default completedWithNoKilling");
    check(!Statistics::qualifiedForBossRemainsBadge,
          "default qualifiedForBossRemainsBadge");
    check(!Statistics::qualifiedForBossChallengeBadge,
          "default qualifiedForBossChallengeBadge");
    check(!Statistics::qualifiedForRandomVictoryBadge,
          "default qualifiedForRandomVictoryBadge");
    check(!Statistics::vaultInjureWarned, "default vaultInjureWarned");
    check(!Statistics::amuletObtained, "default amuletObtained");
    check(!Statistics::gameWon, "default gameWon");
    check(!Statistics::ascended, "default ascended");

    // ------------------------------------------------------------------
    // 2. reset() -- including the one field it must NOT touch.
    // ------------------------------------------------------------------
    {
        // dirty everything reset() owns.
        Statistics::goldCollected = 5;
        Statistics::deepestFloor = 26;
        Statistics::highestAscent = 2;
        Statistics::enemiesSlain = 30;
        Statistics::foodEaten = 4;
        Statistics::itemsCrafted = 6;
        Statistics::piranhasKilled = 7;
        Statistics::hazardAssistedKills = 8;
        Statistics::ankhsUsed = 9;
        Statistics::itemTypesDiscovered.add(spd::findClass(
            "com.teststatistics.ItemA"));
        Statistics::progressScore = 10;
        Statistics::heldItemValue = 11;
        Statistics::treasureScore = 12;
        Statistics::floorsExplored.put(5, 0.5f);
        Statistics::exploreScore = 13;
        Statistics::bossScores = {1, 2, 3, 4, 5};
        Statistics::totalBossScore = 15;
        Statistics::questScores = {5, 4, 3, 2, 1};
        Statistics::totalQuestScore = 15;
        Statistics::winMultiplier = 9.0f;
        Statistics::chalMultiplier = 8.0f;
        Statistics::totalScore = 500;
        Statistics::upgradesUsed = 14;
        Statistics::sneakAttacks = 15;
        Statistics::thrownAttacks = 16;
        Statistics::spawnersAlive = 3;
        Statistics::duration = 100.0f;
        Statistics::qualifiedForNoKilling = true;
        Statistics::qualifiedForBossRemainsBadge = true;
        Statistics::qualifiedForBossChallengeBadge = true;
        Statistics::qualifiedForRandomVictoryBadge = true;
        Statistics::vaultInjureWarned = true;
        Statistics::amuletObtained = true;
        Statistics::gameWon = true;
        Statistics::ascended = true;
        Statistics::completedWithNoKilling = true;

        Statistics::reset();

        checkEq(Statistics::goldCollected, 0, "reset goldCollected");
        checkEq(Statistics::deepestFloor, 0, "reset deepestFloor");
        checkEq(Statistics::highestAscent, 0, "reset highestAscent");
        checkEq(Statistics::enemiesSlain, 0, "reset enemiesSlain");
        checkEq(Statistics::foodEaten, 0, "reset foodEaten");
        checkEq(Statistics::itemsCrafted, 0, "reset itemsCrafted");
        checkEq(Statistics::piranhasKilled, 0, "reset piranhasKilled");
        checkEq(Statistics::hazardAssistedKills, 0, "reset hazardAssistedKills");
        checkEq(Statistics::ankhsUsed, 0, "reset ankhsUsed");
        check(Statistics::itemTypesDiscovered.isEmpty(),
              "reset itemTypesDiscovered");
        checkEq(Statistics::progressScore, 0, "reset progressScore");
        checkEq(Statistics::heldItemValue, 0, "reset heldItemValue");
        checkEq(Statistics::treasureScore, 0, "reset treasureScore");
        checkEq(Statistics::floorsExplored.size, 0, "reset floorsExplored");
        checkEq(Statistics::exploreScore, 0, "reset exploreScore");
        checkEq(Statistics::bossScores.size(), 5, "reset rebinds int[5]");
        checkEq(Statistics::bossScores[0], 0, "reset bossScores zero-filled");
        checkEq(Statistics::totalBossScore, 0, "reset totalBossScore");
        checkEq(Statistics::questScores.size(), 5, "reset rebinds quest int[5]");
        checkEq(Statistics::totalQuestScore, 0, "reset totalQuestScore");
        check(Statistics::winMultiplier == 1.0f,
              "reset sets winMultiplier to 1 (Statistics.java:107)");
        check(Statistics::chalMultiplier == 1.0f,
              "reset sets chalMultiplier to 1 (:108)");
        checkEq(Statistics::totalScore, 0, "reset totalScore");
        checkEq(Statistics::upgradesUsed, 0, "reset upgradesUsed");
        checkEq(Statistics::sneakAttacks, 0, "reset sneakAttacks");
        checkEq(Statistics::thrownAttacks, 0, "reset thrownAttacks");
        checkEq(Statistics::spawnersAlive, 0, "reset spawnersAlive");
        check(Statistics::duration == 0.0f, "reset duration");
        check(!Statistics::qualifiedForNoKilling, "reset qualifiedForNoKilling");
        check(!Statistics::qualifiedForBossRemainsBadge,
              "reset qualifiedForBossRemainsBadge");
        check(!Statistics::qualifiedForBossChallengeBadge,
              "reset qualifiedForBossChallengeBadge");
        check(!Statistics::qualifiedForRandomVictoryBadge,
              "reset reads the randomizedClass seam (default false)");
        check(!Statistics::vaultInjureWarned, "reset vaultInjureWarned");
        check(!Statistics::amuletObtained, "reset amuletObtained");
        check(!Statistics::gameWon, "reset gameWon");
        check(!Statistics::ascended, "reset ascended");
        check(Statistics::completedWithNoKilling,
              "reset does NOT touch completedWithNoKilling (Java quirk: it "
              "is only ever set on victory)");

        // the seam: GamesInProgress.randomizedClass injected.
        Statistics::setRandomizedClassProvider(&randomizedClassYes);
        Statistics::reset();
        check(Statistics::qualifiedForRandomVictoryBadge,
              "reset with the seam true sets the badge (:117)");
        Statistics::setRandomizedClassProvider(nullptr);
        Statistics::reset();
        check(!Statistics::qualifiedForRandomVictoryBadge,
              "nullptr restores the default provider (false)");
    }

    // ------------------------------------------------------------------
    // 3. The save format, key by key, typos included.
    // ------------------------------------------------------------------
    {
        Statistics::reset();
        Statistics::itemsCrafted = 4;
        Statistics::piranhasKilled = 6;
        Statistics::thrownAttacks = 2;
        Statistics::qualifiedForRandomVictoryBadge = true;
        Statistics::gameWon = true;
        Statistics::floorsExplored.put(1, 0.25f);
        Statistics::floorsExplored.put(3, 0.75f);
        Statistics::floorsExplored.put(26, 0.9f);  // outside the written range

        spd::Bundle b;
        Statistics::storeInBundle(b);

        check(b.getInt("potionsCooked") == 4,
              "itemsCrafted stores as the typo key \"potionsCooked\" (:132)");
        check(b.getInt("priranhas") == 6,
              "piranhasKilled stores as the typo key \"priranhas\" (:133)");
        check(b.getInt("thrownAssists") == 2,
              "thrownAttacks stores as the alias key \"thrownAssists\" "
              "(:152)");
        check(b.getBoolean("qualifiedForRandomVictory"),
              "qualifiedForRandomVictoryBadge stores as "
              "\"qualifiedForRandomVictory\" (:163)");
        check(b.getBoolean("won"), "gameWon stores as \"won\" (:166)");

        check(b.contains("flr_expl_1") && b.getFloat("flr_expl_1") == 0.25f,
              "floor 1 stores as flr_expl_1");
        check(!b.contains("flr_expl_2"),
              "a floor never explored stores nothing");
        check(b.getFloat("flr_expl_3") == 0.75f, "floor 3 stores its value");
        check(!b.contains("flr_expl_26"),
              "floor 26 is outside the 1..25 write range -- the format drops "
              "it (Java :140 loop bound)");

        checkEq(static_cast<long long>(b.getIntArray("boss_scores").size()),
                5, "boss_scores stores all five entries");
    }
    {
        // SparseArray iteration is ascending-key, which Dungeon's own walks
        // over floorsExplored.keyArray() depend on.
        Statistics::floorsExplored.clear();
        Statistics::floorsExplored.put(5, 0.5f);
        Statistics::floorsExplored.put(1, 0.1f);
        Statistics::floorsExplored.put(3, 0.3f);
        std::vector<int> keys = Statistics::floorsExplored.keyArray();
        checkEq(static_cast<long long>(keys.size()), 3,
                "keyArray has every key");
        check(keys.size() == 3 && keys[0] == 1 && keys[1] == 3 &&
                  keys[2] == 5,
              "keyArray is ascending regardless of insertion order (libGDX "
              "IntMap bucket order for these keys)");
    }

    // ------------------------------------------------------------------
    // 4. Full round-trip.
    // ------------------------------------------------------------------
    {
        spd::Class* itemA = spd::findClass("com.teststatistics.ItemA");
        spd::Class* itemB = spd::findClass("com.teststatistics.ItemB");
        check(itemA != nullptr && itemB != nullptr,
              "the fixture classes are registered");

        Statistics::reset();
        Statistics::goldCollected = 123;
        Statistics::deepestFloor = 12;
        Statistics::highestAscent = 3;
        Statistics::enemiesSlain = 45;
        Statistics::foodEaten = 6;
        Statistics::itemsCrafted = 7;
        Statistics::piranhasKilled = 8;
        Statistics::hazardAssistedKills = 9;
        Statistics::ankhsUsed = 10;
        Statistics::itemTypesDiscovered.add(itemA);
        Statistics::itemTypesDiscovered.add(itemB);
        Statistics::progressScore = 20;
        Statistics::heldItemValue = 30;
        Statistics::treasureScore = 40;
        Statistics::floorsExplored.put(2, 0.5f);
        Statistics::floorsExplored.put(25, 1.25f);
        Statistics::exploreScore = 50;
        Statistics::bossScores = {1, 2, 3, 4, 5};
        Statistics::totalBossScore = 15;
        Statistics::questScores = {9, 8, 7, 6, 5};
        Statistics::totalQuestScore = 35;
        Statistics::winMultiplier = 1.5f;
        Statistics::chalMultiplier = 2.5f;
        Statistics::totalScore = 999;
        Statistics::upgradesUsed = 13;
        Statistics::sneakAttacks = 14;
        Statistics::thrownAttacks = 15;
        Statistics::spawnersAlive = 2;
        Statistics::duration = 123.5f;
        Statistics::qualifiedForNoKilling = true;
        Statistics::qualifiedForBossRemainsBadge = true;
        Statistics::qualifiedForBossChallengeBadge = true;
        Statistics::qualifiedForRandomVictoryBadge = true;
        Statistics::amuletObtained = true;
        Statistics::gameWon = true;
        Statistics::ascended = true;
        Statistics::completedWithNoKilling = true;

        spd::Bundle sb;
        Statistics::storeInBundle(sb);

        // Simulate a fresh process: reset, then flip the ONE unsaved field
        // so the restore cannot hide behind reset()'s leftovers.
        Statistics::reset();
        Statistics::completedWithNoKilling = false;

        Statistics::restoreFromBundle(sb);

        checkEq(Statistics::goldCollected, 123, "restore goldCollected");
        checkEq(Statistics::deepestFloor, 12, "restore deepestFloor");
        checkEq(Statistics::highestAscent, 3, "restore highestAscent");
        checkEq(Statistics::enemiesSlain, 45, "restore enemiesSlain");
        checkEq(Statistics::foodEaten, 6, "restore foodEaten");
        checkEq(Statistics::itemsCrafted, 7, "restore itemsCrafted");
        checkEq(Statistics::piranhasKilled, 8, "restore piranhasKilled");
        checkEq(Statistics::hazardAssistedKills, 9,
                "restore hazardAssistedKills");
        checkEq(Statistics::ankhsUsed, 10, "restore ankhsUsed");
        checkEq(Statistics::itemTypesDiscovered.size(), 2,
                "restore itemTypesDiscovered");
        check(Statistics::itemTypesDiscovered.contains(itemA) &&
                  Statistics::itemTypesDiscovered.contains(itemB),
              "Class identity round-trips: registry pointers ARE Java's "
              "Class objects");
        checkEq(Statistics::progressScore, 20, "restore progressScore");
        checkEq(Statistics::heldItemValue, 30, "restore heldItemValue");
        checkEq(Statistics::treasureScore, 40, "restore treasureScore");
        check(Statistics::floorsExplored.containsKey(2) &&
                  Statistics::floorsExplored.get(2) == 0.5f,
              "restore floorsExplored entry 2");
        check(Statistics::floorsExplored.containsKey(25) &&
                  Statistics::floorsExplored.get(25) == 1.25f,
              "restore floorsExplored entry 25");
        check(!Statistics::floorsExplored.containsKey(1),
              "floors never explored stay absent");
        checkEq(Statistics::exploreScore, 50, "restore exploreScore");
        checkEq(Statistics::bossScores.size(), 5, "restore bossScores length");
        check(Statistics::bossScores.size() == 5 &&
                  Statistics::bossScores[0] == 1 && Statistics::bossScores[4] == 5,
              "restore bossScores contents");
        checkEq(Statistics::totalBossScore, 15, "restore totalBossScore");
        check(Statistics::questScores.size() == 5 &&
                  Statistics::questScores[0] == 9 && Statistics::questScores[4] == 5,
              "restore questScores");
        checkEq(Statistics::totalQuestScore, 35, "restore totalQuestScore");
        check(Statistics::winMultiplier == 1.5f, "restore winMultiplier");
        check(Statistics::chalMultiplier == 2.5f, "restore chalMultiplier");
        checkEq(Statistics::totalScore, 999, "restore totalScore");
        checkEq(Statistics::upgradesUsed, 13, "restore upgradesUsed");
        checkEq(Statistics::sneakAttacks, 14, "restore sneakAttacks");
        checkEq(Statistics::thrownAttacks, 15, "restore thrownAttacks");
        checkEq(Statistics::spawnersAlive, 2, "restore spawnersAlive");
        check(Statistics::duration == 123.5f, "restore duration");
        check(Statistics::qualifiedForNoKilling,
              "restore qualifiedForNoKilling");
        check(Statistics::qualifiedForBossRemainsBadge,
              "restore qualifiedForBossRemainsBadge");
        check(Statistics::qualifiedForBossChallengeBadge,
              "restore qualifiedForBossChallengeBadge");
        check(Statistics::qualifiedForRandomVictoryBadge,
              "restore qualifiedForRandomVictoryBadge");
        check(Statistics::amuletObtained, "restore amuletObtained");
        check(Statistics::gameWon, "restore gameWon");
        check(Statistics::ascended, "restore ascended");
        check(!Statistics::completedWithNoKilling,
              "completedWithNoKilling is NOT part of the save: the restore "
              "left it exactly as it was (Java never stores it)");
    }

    // ------------------------------------------------------------------
    // 5. Missing keys: Java's opt* zero/fallback semantics, and the rebind
    //    rules.
    // ------------------------------------------------------------------
    {
        // an empty bundle: every read is a zero, the guarded fields fall
        // back, and the item-types else-branch clears.
        spd::Bundle empty;
        Statistics::restoreFromBundle(empty);

        checkEq(Statistics::goldCollected, 0, "empty save: goldCollected 0");
        checkEq(Statistics::deepestFloor, 0, "empty save: deepestFloor 0");
        checkEq(Statistics::enemiesSlain, 0, "empty save: enemiesSlain 0");
        checkEq(Statistics::itemTypesDiscovered.size(), 0,
                "empty save: itemTypesDiscovered cleared (Java :229-231)");
        checkEq(Statistics::floorsExplored.size, 0, "empty save: no floors");
        checkEq(Statistics::bossScores.size(), 5,
                "empty save: bossScores falls back to fresh int[5]");
        checkEq(Statistics::bossScores[2], 0,
                "empty save: the fallback is zero-filled");
        checkEq(Statistics::questScores.size(), 5,
                "empty save: questScores falls back to int[5]");
        check(Statistics::winMultiplier == 0.0f,
              "empty save: winMultiplier reads as 0f");
        check(!Statistics::amuletObtained, "empty save: bools read false");

        // a 3-entry boss_scores REBINDS the vector, because Java reassigns
        // the array reference; a fixed-size array would have truncated.
        spd::Bundle b3;
        b3.putIntArray("boss_scores", std::vector<int>{7, 8, 9});
        Statistics::restoreFromBundle(b3);
        checkEq(static_cast<long long>(Statistics::bossScores.size()), 3,
                "a 3-entry boss_scores rebinds to length 3 (:243)");
        check(Statistics::bossScores.size() == 3 &&
                  Statistics::bossScores[0] == 7 && Statistics::bossScores[1] == 8 &&
                  Statistics::bossScores[2] == 9,
              "the rebound boss_scores holds the save's values");
        checkEq(static_cast<long long>(Statistics::questScores.size()), 5,
                "quest_scores missing -> fresh int[5]");

        // the typo keys are load-bearing on the read side too: a save made
        // by real Java only has those spellings.
        spd::Bundle hand;
        hand.putInt("priranhas", 42);
        hand.putInt("potionsCooked", 5);
        hand.putInt("thrownAssists", 7);
        Statistics::restoreFromBundle(hand);
        checkEq(Statistics::piranhasKilled, 42,
                "old saves restore piranhasKilled from \"priranhas\"");
        checkEq(Statistics::itemsCrafted, 5,
                "old saves restore itemsCrafted from \"potionsCooked\"");
        checkEq(Statistics::thrownAttacks, 7,
                "old saves restore thrownAttacks from \"thrownAssists\"");
    }

    if (g_failures == 0) {
        std::printf("test_statistics: all %d checks passed\n", g_checks);
        return 0;
    }
    std::printf("test_statistics: %d of %d checks FAILED\n", g_failures,
                g_checks);
    return 1;
}
