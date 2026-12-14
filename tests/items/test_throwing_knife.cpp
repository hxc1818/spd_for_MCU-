// Unit tests for the hand-ported ThrowingKnife
// (src/game/.../items/weapon/missiles/ThrowingKnife.{h,cpp}).
//
// WHAT THIS PINS: the Java initialiser data (tier 1, baseUses 5, bones false,
// hit pitch 1.2), the overridden max(int) at level 0 and higher levels, the
// non-hero damageRoll staying inside [min, max], the class identity / Messages
// seam, and a Bundle round-trip through the class registry.
//
// The surprise-attack branch of damageRoll() is NOT pinned: `instanceof Mob`
// has no -fno-rtti seam on Char, Hero's attack target is private (so no target
// can be installed), and the branch's body needs Hero::heroDamageIntRange and
// the Momentum buff, neither of which is ported. It aborts by design.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/MissileWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/ThrowingKnife.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace missiles = spdn::items::weapon::missiles;
namespace weapon = spdn::items::weapon;

const char* const kName =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
    "ThrowingKnife";
const char* const kMissileWeapon =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
    "MissileWeapon";
const char* const kWeapon =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.Weapon";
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

void checkNear(float got, float want, const char* what) {
    ++g_checks;
    const float diff = got > want ? got - want : want - got;
    if (diff > 1e-4f) {
        std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what, got, want);
        ++g_failures;
    }
}

// baseUses is protected (MissileWeapon); this seam reads it without changing
// the class under test.
class TestKnife : public missiles::ThrowingKnife {
public:
    float baseUses_() const { return baseUses; }
};

// ---------------------------------------------------------------------------
// Initialiser (:34-43)
// ---------------------------------------------------------------------------
void testInitializer() {
    TestKnife k;
    checkEq(k.tier, 1, "tier = 1");
    check(!k.bones, "bones = false");
    check(k.hitSoundPitch == 1.2f, "hitSoundPitch = 1.2f");
    checkNear(k.baseUses_(), 5.0f, "baseUses = 5");
    check(k.hitSound_.isEmpty(), "hitSound stays empty (Assets unported)");

    // durabilityPerUse(0) = MAX_DURABILITY / (baseUses * 1.5^0) + 0.001,
    // so this also pins baseUses through the public API.
    checkNear(k.durabilityPerUse(0), 100.0f / 5.0f + 0.001f,
              "baseUses drives durabilityPerUse");
}

// ---------------------------------------------------------------------------
// max(int) (:45-49)
// ---------------------------------------------------------------------------
void testMax() {
    TestKnife k;
    // MissileWeapon::min(lvl) = 2*tier + lvl = 2 + lvl at tier 1.
    checkEq(k.min(0), 2, "min(0)");
    checkEq(k.min(3), 5, "min(3)");

    // ThrowingKnife::max(lvl) = 6*tier + 2*lvl = 6 + 2*lvl at tier 1.
    checkEq(k.max(0), 6, "max(0)");
    checkEq(k.max(1), 8, "max(1)");
    checkEq(k.max(5), 16, "max(5)");
    checkEq(k.max(10), 26, "max(10)");

    // The other side of `tier == 1 ? 2*lvl : tier*lvl`. Tier 2 would not
    // distinguish the branches (tier*lvl == 2*lvl there), so use tier 3.
    k.tier = 3;
    checkEq(k.max(0), 18, "max(0) at tier 3");
    checkEq(k.max(2), 24, "max(2) at tier 3 = 6*3 + 3*2");
    k.tier = 1;

    // No hero in this build: min()/max() are MissileWeapon's no-ring branch.
    checkEq(k.min(), 2, "min() at level 0");
    checkEq(k.max(), 6, "max() at level 0");

    // max() dispatches through buffedLvl() to the override above.
    k.level(3);
    checkEq(k.min(), 5, "min() at +3");
    checkEq(k.max(), 12, "max() at +3");
}

// ---------------------------------------------------------------------------
// damageRoll (:51-73)
// ---------------------------------------------------------------------------
void testDamageRoll() {
    TestKnife k;
    bool inRange = true;
    for (int i = 0; i < 200; ++i) {
        const int d = k.damageRoll(nullptr);
        inRange = inRange && d >= k.min() && d <= k.max();
    }
    check(inRange, "non-hero damageRoll stays in [min, max]");

    // See the file comment: the surprise branch is not reachable in a test.
}

// ---------------------------------------------------------------------------
// Class identity and registry
// ---------------------------------------------------------------------------
void testIdentity() {
    missiles::ThrowingKnife k;
    check(std::string(k.javaClassName()) == kName, "javaClassName");
    check(k.isInstanceOf(kName), "isInstanceOf(ThrowingKnife)");
    check(k.isInstanceOf(kMissileWeapon), "isInstanceOf(MissileWeapon)");
    check(k.isInstanceOf(kWeapon), "isInstanceOf(Weapon)");
    check(!k.isInstanceOf(kMeleeWeapon), "not a MeleeWeapon");
    check(k.messageClass() != nullptr &&
              std::string(k.messageClass()->name) == kName,
          "messageClass name");

    check(spd::findClass(kName) != nullptr, "registry resolves the class");
    spd::Bundlable* const raw = spd::newInstance(kName);
    check(raw != nullptr, "newInstance constructs it");
    if (raw != nullptr) {
        const spd::Ref<missiles::ThrowingKnife> made(
            static_cast<missiles::ThrowingKnife*>(raw));
        checkEq(made->tier, 1, "registry-built tier");
        checkEq(made->max(5), 16, "registry-built max(5)");
    }
}

// ---------------------------------------------------------------------------
// Save format
// ---------------------------------------------------------------------------
void testBundle() {
    missiles::ThrowingKnife k;
    k.level(2);
    k.levelKnown = true;
    k.augment = weapon::Weapon::Augment::SPEED;
    k.spawnedForEffect = true;
    k.extraThrownLeft = true;
    k.setID = 1234567890123LL;

    spd::Bundle saved;
    k.storeInBundle(saved);
    const std::vector<std::string> wantKeys = {
        "quantity",         "level",           "levelKnown",
        "cursed",           "cursedKnown",     "kept_lost",
        "uses_left_to_id",  "available_uses",  "enchant_hardened",
        "curse_infusion_bonus", "mastery_potion_bonus", "augment",
        "set_id",           "spawned",         "durability",
        "extra_left"};
    check(saved.getKeys() == wantKeys,
          "save key order is Item+Weapon+MissileWeapon's (no new state)");

    saved.putString("__className", kName);
    spd::Bundle parent;
    parent.putBundle("it", saved);
    spd::Bundlable* const raw = parent.get("it");
    check(raw != nullptr, "Bundle.get restores through the registry");
    if (raw != nullptr) {
        const spd::Ref<missiles::ThrowingKnife> restored(
            static_cast<missiles::ThrowingKnife*>(raw));
        check(std::string(restored->javaClassName()) == kName,
              "restored class");
        checkEq(restored->level(), 2, "restored level");
        check(restored->levelKnown, "restored levelKnown");
        check(restored->augment == weapon::Weapon::Augment::SPEED,
              "restored augment");
        checkEq(restored->setID, 1234567890123LL, "restored setID");
        check(restored->spawnedForEffect, "restored spawnedForEffect");
        check(restored->extraThrownLeft, "restored extraThrownLeft");
        checkEq(restored->tier, 1, "restored tier");
        checkEq(restored->max(5), 16, "restored max(5)");
    }
}

}  // namespace

int main() {
    testInitializer();
    testMax();
    testDamageRoll();
    testIdentity();
    testBundle();

    if (g_failures == 0) {
        std::printf("test_throwing_knife: all %d checks passed\n", g_checks);
        return 0;
    }
    std::fprintf(stderr, "test_throwing_knife: %d of %d checks FAILED\n",
                 g_failures, g_checks);
    return 1;
}
