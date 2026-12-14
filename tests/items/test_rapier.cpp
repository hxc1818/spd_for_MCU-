// Unit tests for the hand-ported Rapier
// (src/game/.../items/weapon/melee/Rapier.{h,cpp}).
//
// WHAT THIS PINS: the Java stats (tier, DLY, the overridden max(int) and
// defenseFactor), the Messages keys resolved against the real baked text
// data, the ability strings from abilityInfo()/upgradeAbilityStat(), the
// inherited charge decision exposed through abilityChargeUse(), the price
// formula, and a Bundle round-trip through the class registry.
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
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Rapier.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace melee = spdn::items::weapon::melee;

const char* const kName =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Rapier";
const char* const kMeleeWeapon =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.MeleeWeapon";
const char* const kWeapon =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.Weapon";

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
    melee::Rapier r;
    checkEq(r.tier, 1, "rapier tier 1");
    check(!r.bones, "rapier bones = false");
    check(r.hitSoundPitch == 1.3f, "rapier hit pitch 1.3");
    check(r.DLY == 1.0f, "rapier DLY stays 1");

    // MeleeWeapon: min = tier + lvl. Rapier: max = 4*(tier+1) + lvl*(tier+1).
    checkEq(r.min(0), 1, "min(0)");
    checkEq(r.min(3), 4, "min(3)");
    checkEq(r.max(0), 8, "max(0)");
    checkEq(r.max(1), 10, "max(1)");
    checkEq(r.max(5), 18, "max(5)");

    // STRReq(tier,lvl) = (8 + 2*tier) - (int)(sqrt(8*lvl+1)-1)/2
    checkEq(r.STRReq(0), 10, "STRReq(0)");
    checkEq(r.STRReq(1), 9, "STRReq(+1)");
    checkEq(r.STRReq(3), 8, "STRReq(+3)");
    checkEq(r.STRReq(), 10, "STRReq() at level 0");

    checkEq(r.defenseFactor(nullptr), 1, "defenseFactor = 1");

    checkStr(r.name(), "rapier", "name");
    checkStr(r.desc(),
             "A slim straight sword that offers some protection in exchange "
             "for less slashing power.",
             "desc");
    checkStr(r.statsInfo(), "This weapon blocks 0-1 damage.", "stats info");
    checkStr(r.targetingPrompt(), "Select a Target",
             "prompt (from MeleeWeapon)");
    check(r.useTargeting(), "uses targeting (non-empty prompt)");
}

// ---------------------------------------------------------------------------
// Ability text (real Messages data)
// ---------------------------------------------------------------------------
void testAbilityText() {
    melee::Rapier r;

    // levelKnown false: dmgBoost = 5, min(0)=1, max(0)=8 -> 6-13.
    checkStr(r.abilityInfo(),
             "The Duelist can _lunge_ with a rapier at an enemy 1 tile away. "
             "This moves toward the enemy, typically deals _6-13 damage_, and "
             "is guaranteed to hit.",
             "typical ability desc");

    // upgradeAbilityStat(3): dmgBoost = 5 + round(4.5) = 10, min(3)=4,
    // max(3)=14 -> 14-24.
    checkStr(r.upgradeAbilityStat(3), "14-24",
             "upgradeAbilityStat(3) = min(3)+10 - max(3)+10");

    // At +2: dmgBoost = 5 + round(3) = 8, min(2)=3, max(2)=12 -> 11-20.
    r.level(2);
    r.levelKnown = true;
    checkStr(r.abilityInfo(),
             "The Duelist can _lunge_ with a rapier at an enemy 1 tile away. "
             "This moves toward the enemy, deals _11-20 damage_, and is "
             "guaranteed to hit.",
             "ability desc at +2");
    checkStr(r.title(), "rapier +2", "title at +2");
}

// ---------------------------------------------------------------------------
// Charge use and value
// ---------------------------------------------------------------------------
void testChargeAndValue() {
    melee::Rapier r;

    // Rapier does not override baseChargeUse; abilityChargeUse is its public
    // final wrapper.
    check(r.abilityChargeUse(nullptr, nullptr) == 1.0f,
          "charge use with no hero");
    spdn::actors::hero::Hero hero;
    check(r.abilityChargeUse(&hero, nullptr) == 1.0f,
          "charge use with a hero");

    // value(): 20*tier, halved when cursed is known, times level+1.
    checkEq(r.value(), 20, "value +0");
    r.level(2);
    checkEq(r.value(), 20, "value ignores level until known");
    r.levelKnown = true;
    checkEq(r.value(), 60, "value at +2");
    r.cursed = true;
    r.cursedKnown = true;
    checkEq(r.value(), 30, "cursed value halves");
}

// ---------------------------------------------------------------------------
// Class identity and registry
// ---------------------------------------------------------------------------
void testIdentity() {
    melee::Rapier r;
    check(std::string(r.javaClassName()) == kName, "javaClassName");
    check(r.isInstanceOf(kName), "isInstanceOf(Rapier)");
    check(r.isInstanceOf(kMeleeWeapon), "isInstanceOf(MeleeWeapon)");
    check(r.isInstanceOf(kWeapon), "isInstanceOf(Weapon)");
    check(!r.isInstanceOf(
              "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
              "Dagger"),
          "not a Dagger");
    check(r.messageClass() != nullptr &&
              std::string(r.messageClass()->name) == kName,
          "messageClass name");

    check(spd::findClass(kName) != nullptr, "registry resolves the class");
    spd::Bundlable* const raw = spd::newInstance(kName);
    check(raw != nullptr, "newInstance constructs it");
    if (raw != nullptr) {
        const spd::Ref<melee::Rapier> made(
            static_cast<melee::Rapier*>(raw));
        checkEq(made->tier, 1, "registry-built tier");
    }
}

// ---------------------------------------------------------------------------
// Save format
// ---------------------------------------------------------------------------
void testBundle() {
    melee::Rapier r;
    r.level(2);
    r.levelKnown = true;
    r.augment = spdn::items::weapon::Weapon::Augment::SPEED;

    spd::Bundle saved;
    r.storeInBundle(saved);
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
        const spd::Ref<melee::Rapier> restored(
            static_cast<melee::Rapier*>(raw));
        check(std::string(restored->javaClassName()) == kName,
              "restored class");
        checkEq(restored->level(), 2, "restored level");
        check(restored->levelKnown, "restored levelKnown");
        check(restored->augment ==
                  spdn::items::weapon::Weapon::Augment::SPEED,
              "restored augment");
        checkEq(restored->max(5), 18, "restored max(5)");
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
        std::printf("test_rapier: all %d checks passed\n", g_checks);
        return 0;
    }
    std::fprintf(stderr, "test_rapier: %d of %d checks FAILED\n",
                 g_failures, g_checks);
    return 1;
}
