// Unit tests for Wave 32B melee-a: the fourteen hand-ported melee weapons
// (src/game/.../items/weapon/melee/*.{h,cpp}).
//
// WHAT THIS PINS, per class: the Java instance data (tier, ACC/DLY/RCH,
// hitSoundPitch), min(int)/max(int), STRReq(), the overridden
// defenseFactor(), value(), name(), the Messages prompt, the class identity
// seams and registry presence. Where the class defines its own ability text,
// abilityInfo() (typical and at +2), upgradeAbilityStat() and statsInfo() are
// checked against the real baked Messages data.
//
// The nested buffs (Crossbow$ChargedShot, Flail$SpinAbilityTracker) are only
// forward-declared by their headers; this test checks that their JVM names
// are known to the registry, not their behaviour.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/AssassinsBlade.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/BattleAxe.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Crossbow.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Cudgel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Dirk.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Flail.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Gauntlet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Glaive.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Gloves.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Greataxe.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Greatshield.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Greatsword.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/HandAxe.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Katana.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/MeleeWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace melee = spdn::items::weapon::melee;

const char* const kMeleeWeapon =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.MeleeWeapon";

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

void checkStr(const spd::String& got, const char* want, const char* what) {
    ++g_checks;
    if (!got.equals(want)) {
        std::fprintf(stderr, "FAIL: %s\n  got  \"%s\"\n  want \"%s\"\n", what,
                     got.c_str(), want);
        ++g_failures;
    }
}

void checkContains(const spd::String& got, const char* needle,
                   const char* what) {
    ++g_checks;
    if (std::string(got.c_str()).find(needle) == std::string::npos) {
        std::fprintf(stderr, "FAIL: %s\n  got     \"%s\"\n  missing \"%s\"\n",
                     what, got.c_str(), needle);
        ++g_failures;
    }
}

// The mechanical Java data every one of the fourteen shares (and each
// overrides differently). Values come from the Java initializer blocks and
// formulas; min0/max0 are min(0)/max(0), min2/max2 are at +2.
struct Common {
    int tier;
    float pitch;
    float acc;
    float dly;
    int rch;
    int min0;
    int min2;
    int max0;
    int max2;
    int str0;
    int defense;
    int value;
    const char* name;
    // The class's targetingPrompt(): "Select a Target" when it overrides with
    // the Messages key, "" when it inherits MeleeWeapon's null prompt.
    const char* prompt;
};

void checkCommon(melee::MeleeWeapon& w, const char* cls, const Common& e) {
    const std::string p = cls;
    checkEq(w.tier, e.tier, (p + " tier").c_str());
    check(w.hitSoundPitch == e.pitch, (p + " hitSoundPitch").c_str());
    check(w.ACC == e.acc, (p + " ACC").c_str());
    check(w.DLY == e.dly, (p + " DLY").c_str());
    checkEq(w.RCH, e.rch, (p + " RCH").c_str());
    checkEq(w.min(0), e.min0, (p + " min(0)").c_str());
    checkEq(w.min(2), e.min2, (p + " min(2)").c_str());
    checkEq(w.max(0), e.max0, (p + " max(0)").c_str());
    checkEq(w.max(2), e.max2, (p + " max(2)").c_str());
    checkEq(w.STRReq(), e.str0, (p + " STRReq()").c_str());
    checkEq(w.defenseFactor(nullptr), e.defense,
            (p + " defenseFactor").c_str());
    checkEq(w.value(), e.value, (p + " value").c_str());
    checkStr(w.name(), e.name, (p + " name").c_str());
    // Overridden prompts resolve to meleeweapon.prompt through the chain;
    // Crossbow, Flail and Greatshield inherit MeleeWeapon's null prompt,
    // which the port spells as the empty string.
    checkStr(w.targetingPrompt(), e.prompt, (p + " prompt").c_str());
    check(w.isInstanceOf(w.javaClassName()),
          (p + " isInstanceOf self").c_str());
    check(w.isInstanceOf(kMeleeWeapon),
          (p + " isInstanceOf MeleeWeapon").c_str());
    check(spd::findClass(w.javaClassName()) != nullptr,
          (p + " registry").c_str());
    check(w.messageClass() != nullptr &&
              std::string(w.messageClass()->name) == w.javaClassName(),
          (p + " messageClass").c_str());
}

// ---------------------------------------------------------------------------
// Stats, names, prompts, identity
// ---------------------------------------------------------------------------
void testCommon() {
    {
        melee::AssassinsBlade w;
        checkCommon(w, "AssassinsBlade",
                    {4, 0.9f, 1.0f, 1.0f, 1, 4, 6, 20, 30, 16, 0, 80,
                     "assassin's blade", "Select a Target"});
    }
    {
        melee::BattleAxe w;
        checkCommon(w, "BattleAxe",
                    {4, 0.9f, 1.24f, 1.0f, 1, 4, 6, 20, 30, 16, 0, 80,
                     "battle axe", "Select a Target"});
    }
    {
        melee::Crossbow w;
        checkCommon(w, "Crossbow",
                    {4, 1.0f, 1.0f, 1.0f, 1, 4, 6, 20, 28, 16, 0, 80,
                     "crossbow", ""});
        // Crossbow's own dart formulas.
        checkEq(w.dartMin(), 4, "crossbow dartMin() at +0");
        checkEq(w.dartMax(), 12, "crossbow dartMax() at +0");
        checkEq(w.dartMin(2), 6, "crossbow dartMin(2)");
        checkEq(w.dartMax(2), 18, "crossbow dartMax(2)");
    }
    {
        melee::Cudgel w;
        checkCommon(w, "Cudgel",
                    {1, 1.2f, 1.40f, 1.0f, 1, 1, 3, 8, 12, 10, 0, 20,
                     "cudgel", "Select a Target"});
        check(!w.bones, "Cudgel bones = false");
    }
    {
        melee::Dirk w;
        checkCommon(w, "Dirk",
                    {2, 1.0f, 1.0f, 1.0f, 1, 2, 4, 12, 18, 12, 0, 40,
                     "dirk", "Select a Target"});
    }
    {
        melee::Flail w;
        checkCommon(w, "Flail",
                    {4, 0.8f, 0.8f, 1.0f, 1, 4, 6, 35, 51, 16, 0, 80,
                     "flail", ""});
    }
    {
        melee::Gauntlet w;
        checkCommon(w, "Gauntlet",
                    {5, 1.2f, 1.0f, 0.5f, 1, 5, 7, 15, 21, 18, 0, 100,
                     "stone gauntlet", "Select a Target"});
    }
    {
        melee::Glaive w;
        checkCommon(w, "Glaive",
                    {5, 0.8f, 1.0f, 1.5f, 2, 5, 7, 40, 56, 18, 0, 100,
                     "glaive", "Select a Target"});
    }
    {
        melee::Gloves w;
        checkCommon(w, "Gloves",
                    {1, 1.3f, 1.0f, 0.5f, 1, 1, 3, 5, 7, 10, 0, 20,
                     "studded gloves", "Select a Target"});
        check(!w.bones, "Gloves bones = false");
    }
    {
        melee::Greataxe w;
        // STRReq uses tier+1: 20 base, then the weapon formula.
        checkCommon(w, "Greataxe",
                    {5, 1.0f, 1.0f, 1.0f, 1, 5, 7, 45, 57, 20, 0, 100,
                     "greataxe", "Select a Target"});
        checkEq(w.STRReq(3), 18, "Greataxe STRReq(+3) = 20 - 2");
    }
    {
        melee::Greatshield w;
        checkCommon(w, "Greatshield",
                    {5, 1.0f, 1.0f, 1.0f, 1, 5, 7, 18, 26, 18, 6, 100,
                     "greatshield", ""});
        checkEq(w.DRMax(), 6, "Greatshield DRMax() at +0");
        checkEq(w.DRMax(3), 12, "Greatshield DRMax(3)");
    }
    {
        melee::Greatsword w;
        // No max(int) override: MeleeWeapon's 5*(tier+1)+lvl*(tier+1).
        checkCommon(w, "Greatsword",
                    {5, 1.0f, 1.0f, 1.0f, 1, 5, 7, 30, 42, 18, 0, 100,
                     "greatsword", "Select a Target"});
        // CleaveTracker is unported, so the charge is always the default 1.
        checkEq(w.abilityChargeUse(nullptr, nullptr), 1,
                "Greatsword charge without a hero");
    }
    {
        melee::HandAxe w;
        checkCommon(w, "HandAxe",
                    {2, 1.0f, 1.32f, 1.0f, 1, 2, 4, 12, 18, 12, 0, 40,
                     "hand axe", "Select a Target"});
    }
    {
        melee::Katana w;
        checkCommon(w, "Katana",
                    {4, 1.1f, 1.0f, 1.0f, 1, 4, 6, 20, 30, 16, 3, 80,
                     "katana", "Select a Target"});
    }

    // The two nested buffs are known by their JVM binary names.
    check(spd::findClass(
              "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
              "Crossbow$ChargedShot") != nullptr,
          "Crossbow$ChargedShot registered");
    check(spd::findClass(
              "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
              "Flail$SpinAbilityTracker") != nullptr,
          "Flail$SpinAbilityTracker registered");
}

// ---------------------------------------------------------------------------
// statsInfo() (real Messages data)
// ---------------------------------------------------------------------------
void testStatsInfo() {
    checkStr(melee::AssassinsBlade().statsInfo(),
             "This weapon is stronger against unaware enemies.",
             "assassinsblade stats");
    checkStr(melee::BattleAxe().statsInfo(),
             "This is a rather accurate weapon.", "battleaxe stats");
    checkStr(melee::Cudgel().statsInfo(),
             "This is a rather accurate weapon.", "cudgel stats");
    checkStr(melee::Dirk().statsInfo(),
             "This weapon is stronger against unaware enemies.",
             "dirk stats");
    checkContains(melee::Flail().statsInfo(), "This is a rather inaccurate",
                  "flail stats");
    checkStr(melee::Gauntlet().statsInfo(), "This is a very fast weapon.",
             "gauntlet stats");
    checkContains(melee::Glaive().statsInfo(), "This is a rather slow weapon.",
                  "glaive stats");
    checkStr(melee::Gloves().statsInfo(), "This is a very fast weapon.",
             "gloves stats");
    checkStr(melee::Greataxe().statsInfo(), "This weapon is incredibly heavy.",
             "greataxe stats");
    checkContains(melee::Greatshield().statsInfo(),
                  "Typically this weapon blocks 0-6 damage.",
                  "greatshield stats");
    checkStr(melee::Greatsword().statsInfo(), "", "greatsword stats");
    checkStr(melee::HandAxe().statsInfo(),
             "This is a rather accurate weapon.", "handaxe stats");
    checkStr(melee::Katana().statsInfo(), "This weapon blocks 0-3 damage.",
             "katana stats");

    // The identified variants format the real numbers.
    melee::Crossbow xbow;
    xbow.level(2);
    xbow.levelKnown = true;
    xbow.cursedKnown = true;
    checkContains(xbow.statsInfo(), "_6-18 damage_", "crossbow stats at +2");

    melee::Greatshield shield;
    shield.level(2);
    shield.levelKnown = true;
    shield.cursedKnown = true;
    checkStr(shield.statsInfo(),
             "This weapon blocks 0-10 damage. This blocking scales with "
             "upgrades.",
             "greatshield stats at +2");
}

// ---------------------------------------------------------------------------
// Ability text (real Messages data)
// ---------------------------------------------------------------------------
void testAbilityText() {
    {
        melee::AssassinsBlade w;
        checkContains(w.abilityInfo(), "_2 turns of invisibility._",
                      "assassinsblade typical ability");
        checkStr(w.upgradeAbilityStat(3), "5", "assassinsblade upgrade stat");
        w.level(2);
        w.levelKnown = true;
        checkContains(w.abilityInfo(), "_4 turns of invisibility._",
                      "assassinsblade ability at +2");
    }
    {
        melee::BattleAxe w;
        checkContains(w.abilityInfo(), "_9-25 damage_",
                      "battleaxe typical ability");
        checkStr(w.upgradeAbilityStat(2), "14-38",
                 "battleaxe upgrade stat(2)");
        w.level(2);
        w.levelKnown = true;
        checkContains(w.abilityInfo(), "_14-38 damage_",
                      "battleaxe ability at +2");
    }
    {
        melee::Crossbow w;
        checkContains(w.abilityInfo(), "_+3 damage_",
                      "crossbow typical ability damage");
        checkContains(w.abilityInfo(), "_3 more uses_",
                      "crossbow typical ability uses");
        checkStr(w.upgradeAbilityStat(4), "7", "crossbow upgrade stat(4)");
        w.level(2);
        w.levelKnown = true;
        checkContains(w.abilityInfo(), "_+5 damage_",
                      "crossbow ability at +2");
        checkContains(w.abilityInfo(), "_5 more uses_",
                      "crossbow ability uses at +2");
    }
    {
        melee::Cudgel w;
        checkContains(w.abilityInfo(), "_4-11 damage_",
                      "cudgel typical ability");
        checkStr(w.upgradeAbilityStat(2), "9-18", "cudgel upgrade stat(2)");
        w.level(2);
        w.levelKnown = true;
        checkContains(w.abilityInfo(), "_9-18 damage_",
                      "cudgel ability at +2");
    }
    {
        melee::Dirk w;
        checkContains(w.abilityInfo(), "_2 turns of invisibility._",
                      "dirk typical ability");
        checkStr(w.upgradeAbilityStat(3), "5", "dirk upgrade stat(3)");
        w.level(2);
        w.levelKnown = true;
        checkContains(w.abilityInfo(), "_4 turns of invisibility._",
                      "dirk ability at +2");
    }
    {
        melee::Flail w;
        checkContains(w.abilityInfo(), "_+8 damage_",
                      "flail typical ability");
        checkStr(w.upgradeAbilityStat(2), "+12", "flail upgrade stat(2)");
        w.level(2);
        w.levelKnown = true;
        checkContains(w.abilityInfo(), "_+12 damage_",
                      "flail ability at +2");
    }
    {
        melee::Gauntlet w;
        checkContains(w.abilityInfo(), "_+5 damage_",
                      "gauntlet typical ability");
        checkStr(w.upgradeAbilityStat(2), "+7", "gauntlet upgrade stat(2)");
        w.level(2);
        w.levelKnown = true;
        checkContains(w.abilityInfo(), "_+7 damage_",
                      "gauntlet ability at +2");
    }
    {
        melee::Glaive w;
        checkContains(w.abilityInfo(), "_17-52 damage_",
                      "glaive typical ability");
        checkStr(w.upgradeAbilityStat(2), "24-73", "glaive upgrade stat(2)");
        w.level(2);
        w.levelKnown = true;
        checkContains(w.abilityInfo(), "_24-73 damage_",
                      "glaive ability at +2");
    }
    {
        melee::Gloves w;
        checkContains(w.abilityInfo(), "_+3 damage_",
                      "gloves typical ability");
        checkStr(w.upgradeAbilityStat(2), "+5", "gloves upgrade stat(2)");
        w.level(2);
        w.levelKnown = true;
        checkContains(w.abilityInfo(), "_+5 damage_",
                      "gloves ability at +2");
    }
    {
        melee::Greataxe w;
        // Java: min(0)+15 - max(0)+15 with tier 5 (max(0)=5*(tier+4)=45),
        // and items.properties emphasizes the trailing comma.
        checkContains(w.abilityInfo(), "_20-60 damage,_",
                      "greataxe typical ability");
        checkStr(w.upgradeAbilityStat(2), "26-76", "greataxe upgrade stat(2)");
        w.level(2);
        w.levelKnown = true;
        checkContains(w.abilityInfo(), "_26-76 damage,_",
                      "greataxe ability at +2");
    }
    {
        melee::Greatshield w;
        checkContains(w.abilityInfo(), "_3 turns_",
                      "greatshield typical ability");
        checkStr(w.upgradeAbilityStat(4), "7", "greatshield upgrade stat(4)");
        w.level(2);
        w.levelKnown = true;
        checkContains(w.abilityInfo(), "_5 turns_",
                      "greatshield ability at +2");
    }
    {
        melee::Greatsword w;
        checkContains(w.abilityInfo(), "_12-37 damage_",
                      "greatsword typical ability");
        checkStr(w.upgradeAbilityStat(2), "16-51",
                 "greatsword upgrade stat(2)");
        w.level(2);
        w.levelKnown = true;
        checkContains(w.abilityInfo(), "_16-51 damage_",
                      "greatsword ability at +2");
    }
    {
        melee::HandAxe w;
        checkContains(w.abilityInfo(), "_6-16 damage_",
                      "handaxe typical ability");
        // Same formula as abilityInfo at +2: min(2)+7 - max(2)+7 = 11-25.
        checkStr(w.upgradeAbilityStat(2), "11-25", "handaxe upgrade stat(2)");
        w.level(2);
        w.levelKnown = true;
        checkContains(w.abilityInfo(), "_11-25 damage_",
                      "handaxe ability at +2");
    }
    {
        melee::Katana w;
        checkContains(w.abilityInfo(), "_12-28 damage_",
                      "katana typical ability");
        checkStr(w.upgradeAbilityStat(2), "18-42", "katana upgrade stat(2)");
        w.level(2);
        w.levelKnown = true;
        checkContains(w.abilityInfo(), "_18-42 damage_",
                      "katana ability at +2");
    }
}

// ---------------------------------------------------------------------------
// Save format (no new keys: every class inherits Item+Weapon's)
// ---------------------------------------------------------------------------
void testBundle() {
    melee::Katana w;
    w.level(2);
    w.levelKnown = true;

    spd::Bundle saved;
    w.storeInBundle(saved);
    const std::vector<std::string> wantKeys = {
        "quantity",           "level",              "levelKnown",
        "cursed",             "cursedKnown",        "kept_lost",
        "uses_left_to_id",    "available_uses",     "enchant_hardened",
        "curse_infusion_bonus", "mastery_potion_bonus", "augment"};
    check(saved.getKeys() == wantKeys,
          "katana save key order is Item+Weapon's (no new state)");
}

}  // namespace

int main() {
    testCommon();
    testStatsInfo();
    testAbilityText();
    testBundle();

    if (g_failures == 0) {
        std::printf("test_wave32_melee_a: all %d checks passed\n", g_checks);
        return 0;
    }
    std::fprintf(stderr, "test_wave32_melee_a: %d of %d checks FAILED\n",
                 g_failures, g_checks);
    return 1;
}
