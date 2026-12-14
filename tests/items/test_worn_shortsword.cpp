// Unit tests for the hand-ported WornShortsword
// (src/game/.../items/weapon/melee/WornShortsword.{h,cpp}).
//
// WHAT THIS PINS: the Java stats inherited from MeleeWeapon (this class
// overrides no min/max), the Messages keys resolved against the real baked
// text data, the ability strings from abilityInfo()/upgradeAbilityStat(), the
// charge decision exposed through abilityChargeUse(), the price formula, and
// a Bundle round-trip through the class registry.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/MeleeWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/WornShortsword.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace melee = spdn::items::weapon::melee;

const char* const kName =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.WornShortsword";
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

// ---------------------------------------------------------------------------
// Stats, name and prompt
// ---------------------------------------------------------------------------
void testStats() {
    melee::WornShortsword w;
    checkEq(w.tier, 1, "worn shortsword tier 1");
    check(!w.bones, "worn shortsword bones = false");
    check(w.hitSoundPitch == 1.1f, "worn shortsword hit pitch 1.1");

    // MeleeWeapon: min = tier + lvl; max = 5*(tier+1) + lvl*(tier+1). The
    // class overrides neither.
    checkEq(w.min(0), 1, "min(0)");
    checkEq(w.min(3), 4, "min(3)");
    checkEq(w.max(0), 10, "max(0)");
    checkEq(w.max(1), 12, "max(1)");
    checkEq(w.max(5), 20, "max(5)");

    // STRReq(tier,lvl) = (8 + 2*tier) - (int)(sqrt(8*lvl+1)-1)/2
    checkEq(w.STRReq(0), 10, "STRReq(0)");
    checkEq(w.STRReq(1), 9, "STRReq(+1)");
    checkEq(w.STRReq(3), 8, "STRReq(+3)");
    checkEq(w.STRReq(), 10, "STRReq() at level 0");

    checkStr(w.name(), "worn shortsword", "name");
    checkStr(w.desc(),
             "A quite short sword, worn down through heavy use. It is both "
             "weaker and a bit lighter than a shortsword in better condition.",
             "desc");
    checkStr(w.targetingPrompt(), "Select a Target",
             "prompt (from MeleeWeapon)");
    check(w.useTargeting(), "uses targeting (non-empty prompt)");
}

// ---------------------------------------------------------------------------
// Ability text (real Messages data)
// ---------------------------------------------------------------------------
void testAbilityText() {
    melee::WornShortsword w;

    // levelKnown false: dmgBoost = 3, min(0)=1, max(0)=10 -> 4-13.
    checkStr(w.abilityInfo(),
             "The Duelist can _cleave_ an enemy with a worn shortsword. This "
             "typically deals _4-13 damage_ and is guaranteed to hit. If "
             "cleave kills an enemy it is instantaneous and the Duelist can "
             "use cleave again within 5 turns for free.",
             "typical ability desc");

    // upgradeAbilityStat(3): dmgBoost = 6, min(3)=4, max(3)=16 -> 10-22.
    checkStr(w.upgradeAbilityStat(3), "10-22",
             "upgradeAbilityStat(3) = min(3)+6 - max(3)+6");

    // At +2: dmgBoost = 3 + buffedLvl() = 5, min(2)=3, max(2)=14 -> 8-19.
    w.level(2);
    w.levelKnown = true;
    checkStr(w.abilityInfo(),
             "The Duelist can _cleave_ an enemy with a worn shortsword. This "
             "deals _8-19 damage_ and is guaranteed to hit. If cleave kills an "
             "enemy it is instantaneous and the Duelist can use cleave again "
             "within 5 turns for free.",
             "ability desc at +2");
    checkStr(w.title(), "worn shortsword +2", "title at +2");
}

// ---------------------------------------------------------------------------
// Charge use and value
// ---------------------------------------------------------------------------
void testChargeAndValue() {
    melee::WornShortsword w;

    // baseChargeUse is protected; abilityChargeUse is its public final wrapper.
    // With no Sword.CleaveTracker (unported) both paths charge 1.
    check(w.abilityChargeUse(nullptr, nullptr) == 1.0f,
          "charge use with no hero");
    spdn::actors::hero::Hero hero;
    check(w.abilityChargeUse(&hero, nullptr) == 1.0f,
          "charge use with a hero and no cleave tracker");

    // value(): 20*tier, halved when cursed is known, times level+1.
    checkEq(w.value(), 20, "value +0");
    w.level(2);
    checkEq(w.value(), 20, "value ignores level until known");
    w.levelKnown = true;
    checkEq(w.value(), 60, "value at +2");
    w.cursed = true;
    w.cursedKnown = true;
    checkEq(w.value(), 30, "cursed value halves");
}

// ---------------------------------------------------------------------------
// Class identity and registry
// ---------------------------------------------------------------------------
void testIdentity() {
    melee::WornShortsword w;
    check(std::string(w.javaClassName()) == kName, "javaClassName");
    check(w.isInstanceOf(kName), "isInstanceOf(WornShortsword)");
    check(w.isInstanceOf(kMeleeWeapon), "isInstanceOf(MeleeWeapon)");
    check(!w.isInstanceOf(
              "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
              "Dagger"),
          "not a Dagger");
    check(w.messageClass() != nullptr &&
              std::string(w.messageClass()->name) == kName,
          "messageClass name");

    check(spd::findClass(kName) != nullptr, "registry resolves the class");
    spd::Bundlable* const raw = spd::newInstance(kName);
    check(raw != nullptr, "newInstance constructs it");
    if (raw != nullptr) {
        const spd::Ref<melee::WornShortsword> made(
            static_cast<melee::WornShortsword*>(raw));
        checkEq(made->tier, 1, "registry-built tier");
    }
}

// ---------------------------------------------------------------------------
// Save format
// ---------------------------------------------------------------------------
void testBundle() {
    melee::WornShortsword w;
    w.level(2);
    w.levelKnown = true;
    w.augment = spdn::items::weapon::Weapon::Augment::SPEED;

    spd::Bundle saved;
    w.storeInBundle(saved);
    const std::vector<std::string> wantKeys = {
        "quantity",           "level",              "levelKnown",
        "cursed",             "cursedKnown",        "kept_lost",
        "uses_left_to_id",    "available_uses",     "enchant_hardened",
        "curse_infusion_bonus", "mastery_potion_bonus", "augment"};
    check(saved.getKeys() == wantKeys,
          "save key order is Item+Weapon's (no new state)");

    saved.putString("__className", kName);
    spd::Bundle parent;
    parent.putBundle("it", saved);
    spd::Bundlable* const raw = parent.get("it");
    check(raw != nullptr, "Bundle.get restores through the registry");
    if (raw != nullptr) {
        const spd::Ref<melee::WornShortsword> restored(
            static_cast<melee::WornShortsword*>(raw));
        check(std::string(restored->javaClassName()) == kName,
              "restored class");
        checkEq(restored->level(), 2, "restored level");
        check(restored->levelKnown, "restored levelKnown");
        check(restored->augment ==
                  spdn::items::weapon::Weapon::Augment::SPEED,
              "restored augment");
        checkEq(restored->max(5), 20, "restored max(5)");
    }
}

}  // namespace

int main() {
    testStats();
    testAbilityText();
    testChargeAndValue();
    testIdentity();
    testBundle();

    if (g_failures == 0) {
        std::printf("test_worn_shortsword: all %d checks passed\n", g_checks);
        return 0;
    }
    std::fprintf(stderr, "test_worn_shortsword: %d of %d checks FAILED\n",
                 g_failures, g_checks);
    return 1;
}
