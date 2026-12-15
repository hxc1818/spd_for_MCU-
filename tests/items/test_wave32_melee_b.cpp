// Unit tests for the wave-32B hand-ported melee weapons
// (src/game/.../items/weapon/melee/{Longsword,Mace,Quarterstaff,RoundShield,
// RunicBlade,Sai,Scimitar,Shortsword,Sickle,Spear,Sword,WarHammer,WarScythe,
// Whip}.{h,cpp}).
//
// WHAT THIS PINS: each class's Java stats (tier, pitch, ACC/DLY/RCH, min/max,
// STRReq, defenseFactor/DRMax where overridden), the Messages keys resolved
// against the real baked text data, the ability strings from
// abilityInfo()/upgradeAbilityStat(), the prompt decision, the charge
// decision, and the class identity. The twelve classes that register
// themselves are also round-tripped through the class registry; WarHammer and
// WarScythe are NOT (the temporary generated file owns their registration in
// this wave, so the registry may still build the generated twin).
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Longsword.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Mace.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/MeleeWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Quarterstaff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/RoundShield.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/RunicBlade.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Sai.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Scimitar.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Shortsword.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Sickle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Spear.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Sword.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/WarHammer.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/WarScythe.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Whip.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace melee = spdn::items::weapon::melee;

const char* const kMeleeWeapon =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.MeleeWeapon";
const char* const kWeapon =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.Weapon";
const char* const kDagger =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Dagger";

const char* const kLongsword =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Longsword";
const char* const kMace =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Mace";
const char* const kQuarterstaff =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Quarterstaff";
const char* const kRoundShield =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.RoundShield";
const char* const kRunicBlade =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.RunicBlade";
const char* const kSai =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Sai";
const char* const kScimitar =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Scimitar";
const char* const kShortsword =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Shortsword";
const char* const kSickle =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Sickle";
const char* const kSpear =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Spear";
const char* const kSword =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Sword";
const char* const kWarHammer =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.WarHammer";
const char* const kWarScythe =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.WarScythe";
const char* const kWhip =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Whip";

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

// label is prefixed to every check so one failure names its class.
std::string label(const char* cls, const char* what) {
    return std::string(cls) + ": " + what;
}

// The shared MeleeWeapon -> Weapon state. max0/max1 are max(0)/max(1).
void checkStats(const char* cls, melee::MeleeWeapon& w, int tier, float pitch,
                float acc, float dly, int rch, int max0, int max1) {
    checkEq(w.tier, tier, label(cls, "tier").c_str());
    check(w.hitSoundPitch == pitch, label(cls, "hitSoundPitch").c_str());
    check(w.ACC == acc, label(cls, "ACC").c_str());
    check(w.DLY == dly, label(cls, "DLY").c_str());
    checkEq(w.RCH, rch, label(cls, "RCH").c_str());

    // MeleeWeapon: min = tier + lvl; max is the class's formula.
    checkEq(w.min(0), tier, label(cls, "min(0)").c_str());
    checkEq(w.min(2), tier + 2, label(cls, "min(2)").c_str());
    checkEq(w.max(0), max0, label(cls, "max(0)").c_str());
    checkEq(w.max(1), max1, label(cls, "max(1)").c_str());

    // STRReq(tier,lvl) = (8 + 2*tier) - (int)(sqrt(8*lvl+1)-1)/2
    checkEq(w.STRReq(0), 8 + 2 * tier, label(cls, "STRReq(0)").c_str());
    checkEq(w.STRReq(), 8 + 2 * tier, label(cls, "STRReq()").c_str());
}

void checkIdentity(const char* cls, melee::MeleeWeapon& w, const char* name,
                   const char* displayName) {
    check(std::string(w.javaClassName()) == name,
          label(cls, "javaClassName").c_str());
    check(w.isInstanceOf(name), label(cls, "isInstanceOf(self)").c_str());
    check(w.isInstanceOf(kMeleeWeapon),
          label(cls, "isInstanceOf(MeleeWeapon)").c_str());
    check(w.isInstanceOf(kWeapon),
          label(cls, "isInstanceOf(Weapon)").c_str());
    check(!w.isInstanceOf(kDagger), label(cls, "not a Dagger").c_str());
    check(w.messageClass() != nullptr &&
              std::string(w.messageClass()->name) == name,
          label(cls, "messageClass name").c_str());
    checkStr(w.name(), displayName, label(cls, "name").c_str());
}

// Java returns null from MeleeWeapon::targetingPrompt when a class does not
// override it; the port's empty string is that null.
void checkPrompt(const char* cls, melee::MeleeWeapon& w, bool overridden) {
    if (overridden) {
        checkStr(w.targetingPrompt(), "Select a Target",
                 label(cls, "prompt (meleeweapon.prompt)").c_str());
        check(w.useTargeting(), label(cls, "uses targeting").c_str());
    } else {
        check(w.targetingPrompt().empty(),
              label(cls, "no prompt override").c_str());
        check(!w.useTargeting(), label(cls, "does not use targeting").c_str());
    }
}

void checkRegistry(const char* cls, const char* name, int tier) {
    check(spd::findClass(name) != nullptr,
          label(cls, "registry resolves the class").c_str());
    spd::Bundlable* const raw = spd::newInstance(name);
    check(raw != nullptr, label(cls, "newInstance constructs it").c_str());
    if (raw != nullptr) {
        const spd::Ref<melee::MeleeWeapon> made(
            static_cast<melee::MeleeWeapon*>(raw));
        checkEq(made->tier, tier, label(cls, "registry-built tier").c_str());
    }
}

void checkSaveKeys(const char* cls, const spd::Bundle& saved) {
    const std::vector<std::string> wantKeys = {
        "quantity",            "level",               "levelKnown",
        "cursed",              "cursedKnown",         "kept_lost",
        "uses_left_to_id",     "available_uses",      "enchant_hardened",
        "curse_infusion_bonus", "mastery_potion_bonus", "augment"};
    check(saved.getKeys() == wantKeys,
          label(cls, "save key order is Item+Weapon's (no new state)")
              .c_str());
}

// ---------------------------------------------------------------------------
// Longsword -- tier 4, inherited max, CleaveTracker charge test.
// ---------------------------------------------------------------------------
void testLongsword() {
    melee::Longsword w;
    checkStats("longsword", w, 4, 1.0f, 1.0f, 1.0f, 1, 25, 30);
    checkPrompt("longsword", w, true);
    checkEq(w.defenseFactor(nullptr), 0, "longsword: no defence bonus");

    checkStr(w.abilityInfo(),
             "The Duelist can _cleave_ an enemy with a longsword. This "
             "typically deals _10-31 damage_ and is guaranteed to hit. If "
             "cleave kills an enemy it is instantaneous and the Duelist can "
             "use cleave again within 5 turns for free.",
             "longsword: typical ability desc");
    checkStr(w.upgradeAbilityStat(3), "16-49",
             "longsword: upgradeAbilityStat(3)");

    w.level(2);
    w.levelKnown = true;
    checkStr(w.abilityInfo(),
             "The Duelist can _cleave_ an enemy with a longsword. This deals "
             "_14-43 damage_ and is guaranteed to hit. If cleave kills an "
             "enemy it is instantaneous and the Duelist can use cleave again "
             "within 5 turns for free.",
             "longsword: ability desc at +2");
    checkStr(w.title(), "longsword +2", "longsword: title at +2");

    // baseChargeUse: no Sword.CleaveTracker (unported) -> 1 charge.
    check(w.abilityChargeUse(nullptr, nullptr) == 1.0f,
          "longsword: charge use with no hero");
    spdn::actors::hero::Hero hero;
    check(w.abilityChargeUse(&hero, nullptr) == 1.0f,
          "longsword: charge use with a hero and no cleave tracker");

    checkIdentity("longsword", w, kLongsword, "longsword");
    checkRegistry("longsword", kLongsword, 4);
}

// ---------------------------------------------------------------------------
// Mace -- tier 3, ACC 1.28, max override.
// ---------------------------------------------------------------------------
void testMace() {
    melee::Mace w;
    checkStats("mace", w, 3, 1.0f, 1.28f, 1.0f, 1, 16, 20);
    checkPrompt("mace", w, true);

    checkStr(w.statsInfo(), "This is a rather accurate weapon.",
             "mace: stats info");
    checkStr(w.abilityInfo(),
             "The Duelist can perform a _heavy blow_ with a mace. This "
             "concentrated attack typically deals _8-21 damage_ if it "
             "surprised the enemy, and dazes them for 5 turns which reduces "
             "accuracy and evasion by 50%. Heavy blow always hits but deals "
             "regular damage if it does not surprise the enemy.",
             "mace: typical ability desc");
    checkStr(w.upgradeAbilityStat(3), "16-38",
             "mace: upgradeAbilityStat(3)");

    checkIdentity("mace", w, kMace, "mace");
    checkRegistry("mace", kMace, 3);
}

// ---------------------------------------------------------------------------
// Quarterstaff -- tier 2, max override, 2 defence, nested DefensiveStance.
// ---------------------------------------------------------------------------
void testQuarterstaff() {
    melee::Quarterstaff w;
    checkStats("quarterstaff", w, 2, 1.0f, 1.0f, 1.0f, 1, 12, 15);
    checkPrompt("quarterstaff", w, false);
    checkEq(w.defenseFactor(nullptr), 2, "quarterstaff: 2 extra defence");

    checkStr(w.statsInfo(), "This weapon blocks 0-2 damage.",
             "quarterstaff: stats info");
    checkStr(w.abilityInfo(),
             "The Duelist can assume a _defensive stance_ with a "
             "quarterstaff. This stance takes no time to activate and triples "
             "her evasion typically for _4 turns._",
             "quarterstaff: typical ability desc");
    checkStr(w.upgradeAbilityStat(3), "7",
             "quarterstaff: upgradeAbilityStat(3)");

    w.level(2);
    w.levelKnown = true;
    checkStr(w.abilityInfo(),
             "The Duelist can assume a _defensive stance_ with a "
             "quarterstaff. This stance takes no time to activate and triples "
             "her evasion for _6 turns._",
             "quarterstaff: ability desc at +2");

    checkIdentity("quarterstaff", w, kQuarterstaff, "quarterstaff");
    checkRegistry("quarterstaff", kQuarterstaff, 2);
}

// ---------------------------------------------------------------------------
// RoundShield -- tier 3, DRMax, statsInfo, nested GuardTracker.
// ---------------------------------------------------------------------------
void testRoundShield() {
    melee::RoundShield w;
    checkStats("round shield", w, 3, 1.0f, 1.0f, 1.0f, 1, 12, 14);
    checkPrompt("round shield", w, false);

    checkEq(w.DRMax(), 4, "round shield: DRMax at +0");
    checkEq(w.DRMax(3), 7, "round shield: DRMax(3)");
    checkEq(w.defenseFactor(nullptr), 4, "round shield: defence = DRMax");

    checkStr(w.statsInfo(),
             "Typically this weapon blocks 0-4 damage. This blocking scales "
             "with upgrades.",
             "round shield: typical stats info");
    checkStr(w.abilityInfo(),
             "The Duelist can _guard_ herself with a round shield, completely "
             "negating all physical or magical attacks made against her "
             "typically for _5 turns_. Once the Duelist has blocked an "
             "attack, attacking back or using magic will end guarding.",
             "round shield: typical ability desc");
    checkStr(w.upgradeAbilityStat(3), "8",
             "round shield: upgradeAbilityStat(3)");

    w.level(2);
    w.levelKnown = true;
    w.cursedKnown = true;
    checkEq(w.defenseFactor(nullptr), 6, "round shield: defence at +2");
    checkStr(w.statsInfo(),
             "This weapon blocks 0-6 damage. This blocking scales with "
             "upgrades.",
             "round shield: stats info at +2");
    checkStr(w.abilityInfo(),
             "The Duelist can _guard_ herself with a round shield, completely "
             "negating all physical or magical attacks made against her for "
             "_7 turns_. Once the Duelist has blocked an attack, attacking "
             "back or using magic will end guarding.",
             "round shield: ability desc at +2");

    checkIdentity("round shield", w, kRoundShield, "round shield");
    checkRegistry("round shield", kRoundShield, 3);
}

// ---------------------------------------------------------------------------
// RunicBlade -- tier 4 with tier-5 scaling.
// ---------------------------------------------------------------------------
void testRunicBlade() {
    melee::RunicBlade w;
    checkStats("runic blade", w, 4, 1.0f, 1.0f, 1.0f, 1, 20, 26);
    checkPrompt("runic blade", w, true);

    checkStr(w.statsInfo(), "This weapon benefits more from upgrades.",
             "runic blade: stats info");
    checkStr(w.abilityInfo(),
             "The Duelist can perform a _runic slash_ with a runic blade. "
             "This attack is guaranteed to hit and typically has _+300% "
             "enchantment power._",
             "runic blade: typical ability desc");
    checkStr(w.upgradeAbilityStat(3), "+450%",
             "runic blade: upgradeAbilityStat(3)");

    checkIdentity("runic blade", w, kRunicBlade, "runic blade");
    checkRegistry("runic blade", kRunicBlade, 4);
}

// ---------------------------------------------------------------------------
// Sai -- tier 3, DLY 0.5, nested ComboStrikeTracker.
// ---------------------------------------------------------------------------
void testSai() {
    melee::Sai w;
    checkStats("sai", w, 3, 1.3f, 1.0f, 0.5f, 1, 10, 12);
    checkPrompt("sai", w, true);

    checkStr(w.statsInfo(), "This is a very fast weapon.", "sai: stats info");
    checkStr(w.abilityInfo(),
             "The Duelist can perform a _combo strike_ with sai. This attack "
             "is guaranteed to hit and typically deals _+4 damage_ for each "
             "time the Duelist has hit with a regular melee or thrown weapon "
             "attack. Not hitting for 5 turns (15 after a kill) resets this "
             "combo.",
             "sai: typical ability desc");
    checkStr(w.upgradeAbilityStat(3), "+7", "sai: upgradeAbilityStat(3)");

    checkIdentity("sai", w, kSai, "sai");
    checkRegistry("sai", kSai, 3);
}

// ---------------------------------------------------------------------------
// Scimitar -- tier 3, DLY 0.8, nested SwordDance.
// ---------------------------------------------------------------------------
void testScimitar() {
    melee::Scimitar w;
    checkStats("scimitar", w, 3, 1.2f, 1.0f, 0.8f, 1, 16, 20);
    checkPrompt("scimitar", w, false);

    checkStr(w.statsInfo(), "This is a rather fast weapon.",
             "scimitar: stats info");
    checkStr(w.abilityInfo(),
             "The Duelist can perform a _sword dance_ with a scimitar. This "
             "stance takes no time to activate and grants the Duelist +60% "
             "attack speed and +50% accuracy typically for _4 turns._",
             "scimitar: typical ability desc");
    checkStr(w.upgradeAbilityStat(3), "7",
             "scimitar: upgradeAbilityStat(3)");

    checkIdentity("scimitar", w, kScimitar, "scimitar");
    checkRegistry("scimitar", kScimitar, 3);
}

// ---------------------------------------------------------------------------
// Shortsword -- tier 2, inherited max, CleaveTracker charge test.
// ---------------------------------------------------------------------------
void testShortsword() {
    melee::Shortsword w;
    checkStats("shortsword", w, 2, 1.1f, 1.0f, 1.0f, 1, 15, 18);
    checkPrompt("shortsword", w, true);

    checkStr(w.abilityInfo(),
             "The Duelist can _cleave_ an enemy with a shortsword. This "
             "typically deals _6-19 damage_ and is guaranteed to hit. If "
             "cleave kills an enemy it is instantaneous and the Duelist can "
             "use cleave again within 5 turns for free.",
             "shortsword: typical ability desc");
    checkStr(w.upgradeAbilityStat(3), "12-31",
             "shortsword: upgradeAbilityStat(3)");

    check(w.abilityChargeUse(nullptr, nullptr) == 1.0f,
          "shortsword: charge use with no hero");
    spdn::actors::hero::Hero hero;
    check(w.abilityChargeUse(&hero, nullptr) == 1.0f,
          "shortsword: charge use with a hero and no cleave tracker");

    checkIdentity("shortsword", w, kShortsword, "shortsword");
    checkRegistry("shortsword", kShortsword, 2);
}

// ---------------------------------------------------------------------------
// Sickle -- tier 2, ACC 0.68, nested HarvestBleedTracker.
// ---------------------------------------------------------------------------
void testSickle() {
    melee::Sickle w;
    checkStats("sickle", w, 2, 1.0f, 0.68f, 1.0f, 1, 20, 23);
    checkPrompt("sickle", w, true);

    checkStr(w.statsInfo(), "This is a rather inaccurate weapon.",
             "sickle: stats info");
    // The typical branch passes the raw bleed amount (Java does not augment
    // it there); the +N branch does.
    checkStr(w.abilityInfo(),
             "The Duelist can _harvest_ an enemy with a sickle. This "
             "devastating attack is guaranteed to hit and typically deals "
             "_15 damage_. This damage is applied as bleeding if the target "
             "isn't immune.",
             "sickle: typical ability desc");
    checkStr(w.upgradeAbilityStat(3), "23",
             "sickle: upgradeAbilityStat(3) = round(15+2.5*3)");

    checkIdentity("sickle", w, kSickle, "sickle");
    checkRegistry("sickle", kSickle, 2);
}

// ---------------------------------------------------------------------------
// Spear -- tier 2, DLY 1.5, RCH 2.
// ---------------------------------------------------------------------------
void testSpear() {
    melee::Spear w;
    checkStats("spear", w, 2, 0.9f, 1.0f, 1.5f, 2, 20, 24);
    checkPrompt("spear", w, true);

    checkStr(w.abilityInfo(),
             "The Duelist can use the tip of a spear to _spike_ an enemy that "
             "is in range but not adjacent. This typically deals _11-29 "
             "damage_, knocks the enemy back, and is guaranteed to hit.",
             "spear: typical ability desc");
    checkStr(w.upgradeAbilityStat(3), "20-47",
             "spear: upgradeAbilityStat(3)");

    checkIdentity("spear", w, kSpear, "spear");
    checkRegistry("spear", kSpear, 2);
}

// ---------------------------------------------------------------------------
// Sword -- tier 3, inherited max, CleaveTracker charge test.
// ---------------------------------------------------------------------------
void testSword() {
    melee::Sword w;
    checkStats("sword", w, 3, 1.0f, 1.0f, 1.0f, 1, 20, 24);
    checkPrompt("sword", w, true);

    checkStr(w.abilityInfo(),
             "The Duelist can _cleave_ an enemy with a sword. This typically "
             "deals _8-25 damage_ and is guaranteed to hit. If cleave kills "
             "an enemy it is instantaneous and the Duelist can use cleave "
             "again within 5 turns for free.",
             "sword: typical ability desc");
    checkStr(w.upgradeAbilityStat(3), "14-40",
             "sword: upgradeAbilityStat(3)");

    check(w.abilityChargeUse(nullptr, nullptr) == 1.0f,
          "sword: charge use with no hero");
    spdn::actors::hero::Hero hero;
    check(w.abilityChargeUse(&hero, nullptr) == 1.0f,
          "sword: charge use with a hero and no cleave tracker");

    checkIdentity("sword", w, kSword, "sword");
    checkRegistry("sword", kSword, 3);
}

// ---------------------------------------------------------------------------
// WarHammer -- tier 5, ACC 1.20. Registration stays in the generated file.
// ---------------------------------------------------------------------------
void testWarHammer() {
    melee::WarHammer w;
    checkStats("war hammer", w, 5, 1.0f, 1.20f, 1.0f, 1, 24, 30);
    checkPrompt("war hammer", w, true);

    checkStr(w.statsInfo(), "This is a rather accurate weapon.",
             "war hammer: stats info");
    checkStr(w.abilityInfo(),
             "The Duelist can perform a _heavy blow_ with a war hammer. This "
             "concentrated attack typically deals _11-30 damage_ if it "
             "surprised the enemy, and dazes them for 5 turns which reduces "
             "accuracy and evasion by 50%. Heavy blow always hits but deals "
             "regular damage if it does not surprise the enemy.",
             "war hammer: typical ability desc");
    checkStr(w.upgradeAbilityStat(3), "19-53",
             "war hammer: upgradeAbilityStat(3)");

    checkIdentity("war hammer", w, kWarHammer, "war hammer");

    // No registry round-trip: the temporary generated file registers the
    // generated twin, so a cast of newInstance() to this class would be UB.
    check(spd::findClass(kWarHammer) != nullptr,
          "war hammer: a registration exists");

    spd::Bundle saved;
    w.storeInBundle(saved);
    checkSaveKeys("war hammer", saved);
}

// ---------------------------------------------------------------------------
// WarScythe -- tier 5, ACC 0.80. Registration stays in the generated file.
// ---------------------------------------------------------------------------
void testWarScythe() {
    melee::WarScythe w;
    checkStats("war scythe", w, 5, 0.9f, 0.80f, 1.0f, 1, 40, 46);
    checkPrompt("war scythe", w, true);

    checkStr(w.statsInfo(), "This is a rather inaccurate weapon.",
             "war scythe: stats info");
    checkStr(w.abilityInfo(),
             "The Duelist can _harvest_ an enemy with a war scythe. This "
             "devastating attack is guaranteed to hit and typically deals "
             "_30 damage_. This damage is applied as bleeding if the target "
             "isn't immune.",
             "war scythe: typical ability desc");
    checkStr(w.upgradeAbilityStat(3), "44",
             "war scythe: upgradeAbilityStat(3) = round(30+4.5*3)");

    checkIdentity("war scythe", w, kWarScythe, "war scythe");

    // No registry round-trip: see testWarHammer.
    check(spd::findClass(kWarScythe) != nullptr,
          "war scythe: a registration exists");

    spd::Bundle saved;
    w.storeInBundle(saved);
    checkSaveKeys("war scythe", saved);
}

// ---------------------------------------------------------------------------
// Whip -- tier 3, RCH 3. Also carries the Bundle round-trip.
// ---------------------------------------------------------------------------
void testWhip() {
    melee::Whip w;
    checkStats("whip", w, 3, 1.1f, 1.0f, 1.0f, 3, 15, 18);
    checkPrompt("whip", w, false);

    checkStr(w.statsInfo(), "This weapon has tremendous reach.",
             "whip: stats info");
    checkStr(w.abilityInfo(),
             "The Duelist can _lash_ all enemies around her with a whip. "
             "This ability typically deals _3-15 damage_, attacks all enemies "
             "within attack range, and is guaranteed to hit.",
             "whip: typical ability desc");
    checkStr(w.upgradeAbilityStat(3), "6-24",
             "whip: upgradeAbilityStat(3)");

    checkIdentity("whip", w, kWhip, "whip");
    checkRegistry("whip", kWhip, 3);
}

// ---------------------------------------------------------------------------
// Save format: the shared Item+Weapon keys, and one full registry round-trip.
// ---------------------------------------------------------------------------
void testBundle() {
    melee::Whip w;
    w.level(2);
    w.levelKnown = true;
    w.augment = spdn::items::weapon::Weapon::Augment::SPEED;

    spd::Bundle saved;
    w.storeInBundle(saved);
    checkSaveKeys("whip", saved);

    saved.putString("__className", kWhip);
    spd::Bundle parent;
    parent.putBundle("it", saved);
    spd::Bundlable* const raw = parent.get("it");
    check(raw != nullptr, "whip: Bundle.get restores through the registry");
    if (raw != nullptr) {
        const spd::Ref<melee::Whip> restored(static_cast<melee::Whip*>(raw));
        check(std::string(restored->javaClassName()) == kWhip,
              "whip: restored class");
        checkEq(restored->level(), 2, "whip: restored level");
        check(restored->levelKnown, "whip: restored levelKnown");
        check(restored->augment ==
                  spdn::items::weapon::Weapon::Augment::SPEED,
              "whip: restored augment");
        checkEq(restored->max(5), 30, "whip: restored max(5)");
    }

    // value(): 20*tier, times level+1 when known, halved when cursed is known.
    melee::Longsword l;
    checkEq(l.value(), 80, "longsword: value +0");
    l.level(2);
    checkEq(l.value(), 80, "longsword: value ignores level until known");
    l.levelKnown = true;
    checkEq(l.value(), 240, "longsword: value at +2");
    l.cursed = true;
    l.cursedKnown = true;
    checkEq(l.value(), 120, "longsword: cursed value halves");
}

}  // namespace

int main() {
    testLongsword();
    testMace();
    testQuarterstaff();
    testRoundShield();
    testRunicBlade();
    testSai();
    testScimitar();
    testShortsword();
    testSickle();
    testSpear();
    testSword();
    testWarHammer();
    testWarScythe();
    testWhip();
    testBundle();

    if (g_failures == 0) {
        std::printf("test_wave32_melee_b: all %d checks passed\n", g_checks);
        return 0;
    }
    std::fprintf(stderr, "test_wave32_melee_b: %d of %d checks FAILED\n",
                 g_failures, g_checks);
    return 1;
}
