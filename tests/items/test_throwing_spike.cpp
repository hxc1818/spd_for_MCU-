// Unit tests for the hand-ported ThrowingSpike
// (src/game/.../items/weapon/missiles/ThrowingSpike.{h,cpp}).
//
// WHAT THIS PINS: the Java initialiser fields (tier 1, baseUses 12, bones
// false, hitSoundPitch 1.2, inherited stackable/quantity/THROW/targeting), the
// inherited min/max/STRReq formulas at level 0, durabilityPerUse driven by
// baseUses, value(), the class identity/MessageClass chain, and a Bundle
// store/restore round trip through the class registry.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/MissileWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/ThrowingSpike.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace missiles = spdn::items::weapon::missiles;
namespace weapon = spdn::items::weapon;

const char* const kName =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.ThrowingSpike";
const char* const kMissileWeapon =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.MissileWeapon";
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

void checkNear(float got, float want, const char* what) {
    ++g_checks;
    const float diff = got > want ? got - want : want - got;
    if (diff > 1e-4f) {
        std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what, got, want);
        ++g_failures;
    }
}

// Protected-state seams for the checks (the same shape as test_missile_weapon's
// TestMissile).
class ThrowingSpikeProbe : public missiles::ThrowingSpike {
public:
    float baseUses_() const { return baseUses; }
    float durability_() const { return durability; }
};

// ---------------------------------------------------------------------------
// Initialiser
// ---------------------------------------------------------------------------
void testInitializer() {
    missiles::ThrowingSpike s;
    checkEq(s.tier, 1, "tier = 1");
    check(!s.bones, "bones = false");
    check(s.stackable, "stackable inherits true from MissileWeapon");
    checkEq(s.quantity(), 3, "default quantity 3");
    checkEq(s.defaultQuantity(), 3, "defaultQuantity() 3");
    check(s.usesTargeting, "usesTargeting inherits true");
    check(s.defaultAction().equals(spdn::items::Item::AC_THROW),
          "default action is THROW");
    checkNear(s.hitSoundPitch, 1.2f, "hitSoundPitch = 1.2");
    check(s.hitSound_.isEmpty(), "hitSound asset id is unported (empty)");
    checkEq(s.image_, spd::game::com::shatteredpixel::shatteredpixeldungeon::sprites::ItemSpriteSheet::THROWING_SPIKE, "image is THROWING_SPIKE");

    ThrowingSpikeProbe p;
    checkNear(p.baseUses_(), 12.0f, "baseUses = 12");
    checkNear(p.durability_(), 100.0f, "durability starts at max");
}

// ---------------------------------------------------------------------------
// Inherited stats at level 0
// ---------------------------------------------------------------------------
void testStats() {
    missiles::ThrowingSpike s;

    // MissileWeapon: min = 2*tier + lvl, max = 5*tier + tier*lvl.
    checkEq(s.min(0), 2, "min(0) = 2*tier");
    checkEq(s.max(0), 5, "max(0) = 5*tier");
    checkEq(s.min(), 2, "min() with no hero");
    checkEq(s.max(), 5, "max() with no hero");

    // MissileWeapon: STRReq(lvl) = (8 + 2*tier) - decrease - 1.
    checkEq(s.STRReq(0), 9, "STRReq(0) = 8+2*tier-1");
    checkEq(s.STRReq(), 9, "STRReq() at level 0");

    // baseUses = 12 -> 12 uses at +0, 100/12 per use (+ rounding epsilon).
    checkNear(s.durabilityPerUse(0), 100.0f / 12.0f + 0.001f,
              "durabilityPerUse(0) uses baseUses 12");
    checkNear(s.durabilityPerUse(), 100.0f / 12.0f + 0.001f,
              "durabilityPerUse() at level 0");

    // value = 5*tier*quantity.
    checkEq(s.value(), 15, "value = 5*tier*quantity");
}

// ---------------------------------------------------------------------------
// Class identity and registry
// ---------------------------------------------------------------------------
void testIdentity() {
    missiles::ThrowingSpike s;
    check(std::strcmp(s.javaClassName(), kName) == 0, "javaClassName");
    check(s.isInstanceOf(kName), "isInstanceOf(ThrowingSpike)");
    check(s.isInstanceOf(kMissileWeapon), "isInstanceOf(MissileWeapon)");
    check(s.isInstanceOf(kWeapon), "isInstanceOf(Weapon)");
    check(!s.isInstanceOf(
              "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
              "Dagger"),
          "not a Dagger");
    check(s.messageClass() != nullptr &&
              std::strcmp(s.messageClass()->name, kName) == 0,
          "messageClass name");

    check(spd::findClass(kName) != nullptr, "registry resolves the class");
    spd::Bundlable* const raw = spd::newInstance(kName);
    check(raw != nullptr, "newInstance constructs it");
    if (raw != nullptr) {
        const spd::Ref<missiles::ThrowingSpike> made(
            static_cast<missiles::ThrowingSpike*>(raw));
        checkEq(made->tier, 1, "registry-built tier");
        check(!made->bones, "registry-built bones");
        checkNear(made->hitSoundPitch, 1.2f, "registry-built pitch");
        checkNear(made->durabilityPerUse(0), 100.0f / 12.0f + 0.001f,
                  "registry-built baseUses");
    }
}

// ---------------------------------------------------------------------------
// Save format
// ---------------------------------------------------------------------------
void testBundle() {
    missiles::ThrowingSpike s;
    s.level(2);
    s.levelKnown = true;
    s.augment = weapon::Weapon::Augment::SPEED;
    s.setID = 1234567890123LL;
    s.spawnedForEffect = true;
    s.extraThrownLeft = true;
    s.damage(10.0f);  // durability 100 -> 90

    spd::Bundle saved;
    s.storeInBundle(saved);
    // ThrowingSpike adds no state: the keys are Item+Weapon+MissileWeapon's.
    const std::vector<std::string> wantKeys = {
        "quantity",           "level",              "levelKnown",
        "cursed",             "cursedKnown",        "kept_lost",
        "uses_left_to_id",    "available_uses",     "enchant_hardened",
        "curse_infusion_bonus", "mastery_potion_bonus", "augment",
        "set_id",             "spawned",            "durability",
        "extra_left"};
    check(saved.getKeys() == wantKeys,
          "save key order is Item+Weapon+MissileWeapon's (no new state)");

    saved.putString("__className", kName);
    spd::Bundle parent;
    parent.putBundle("it", saved);
    spd::Bundlable* const raw = parent.get("it");
    check(raw != nullptr, "Bundle.get restores through the registry");
    if (raw != nullptr) {
        const spd::Ref<missiles::ThrowingSpike> restored(
            static_cast<missiles::ThrowingSpike*>(raw));
        check(std::strcmp(restored->javaClassName(), kName) == 0,
              "restored class");
        // The constructor runs before restore, so the class data is present.
        checkEq(restored->tier, 1, "restored tier");
        check(!restored->bones, "restored bones");
        checkNear(restored->hitSoundPitch, 1.2f, "restored hitSoundPitch");
        // The restored item carries the saved SPEED augment, so 12 uses
        // become 12/(2/3) = 18 (durabilityPerUse divides by delayFactor).
        checkNear(restored->durabilityPerUse(0), 100.0f / 18.0f + 0.001f,
                  "restored baseUses (speed augment: 12/(2/3) = 18 uses)");

        checkEq(restored->level(), 2, "restored level");
        check(restored->levelKnown, "restored levelKnown");
        check(restored->augment == weapon::Weapon::Augment::SPEED,
              "restored augment");
        checkEq(restored->setID, 1234567890123LL, "restored setID");
        check(restored->spawnedForEffect, "restored spawnedForEffect");
        check(restored->extraThrownLeft, "restored extraThrownLeft");
        checkNear(restored->durabilityLeft(), 90.0f, "restored durability");
        checkEq(restored->max(0), 5, "restored max(0)");
    }
}

}  // namespace

int main() {
    testInitializer();
    testStats();
    testIdentity();
    testBundle();

    if (g_failures == 0) {
        std::printf("test_throwing_spike: all %d checks passed\n", g_checks);
        return 0;
    }
    std::fprintf(stderr, "test_throwing_spike: %d of %d checks FAILED\n",
                 g_failures, g_checks);
    return 1;
}
