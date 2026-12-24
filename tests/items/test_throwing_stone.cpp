// Unit tests for the hand-ported ThrowingStone
// (src/game/.../items/weapon/missiles/ThrowingStone.{h,cpp}).
//
// WHAT THIS PINS: the Java instance initializer (tier 1, baseUses 5,
// sticky = false, bones = false, hitSoundPitch 1.1, plus the inherited
// stackable/default-quantity/THROW/targeting state), value() = half of
// MissileWeapon::value() rounded like Java's Math.round(float) (floor(x+0.5),
// so 7.5 becomes 8 -- not integer division), the class identity, and a Bundle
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
#include "compat/java_string.h"
#include "compat/java_list.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/MissileWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/ThrowingStone.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace missiles = spdn::items::weapon::missiles;
namespace weapon = spdn::items::weapon;

const char* const kName =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
    "ThrowingStone";
const char* const kMissileWeapon =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
    "MissileWeapon";
const char* const kWeapon =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.Weapon";
const char* const kDart =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.darts."
    "Dart";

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

// Test seams: the initializer writes protected base fields, and value() is
// defined against MissileWeapon::value(). This subclass exposes both without
// changing any behaviour (it overrides nothing).
class StoneFixture : public missiles::ThrowingStone {
public:
    float baseUses_() const { return baseUses; }
    bool sticky_() const { return sticky; }
    float durability_() const { return durability; }
    void setDurability_(float v) { durability = v; }

    // Qualified call = Java's super.value(): the base implementation, not
    // virtual dispatch back into ThrowingStone::value().
    int baseValue() { return missiles::MissileWeapon::value(); }
};

// ---------------------------------------------------------------------------
// Construction
// ---------------------------------------------------------------------------
void testInitializer() {
    StoneFixture s;

    checkEq(s.tier, 1, "tier = 1");
    checkNear(s.baseUses_(), 5.0f, "baseUses = 5");
    check(!s.sticky_(), "sticky = false");
    check(!s.bones, "bones = false");
    checkNear(s.hitSoundPitch, 1.1f, "hitSoundPitch = 1.1");

    // Asset-layer gaps, documented in the header.
    checkEq(s.image_, spd::game::com::shatteredpixel::shatteredpixeldungeon::sprites::ItemSpriteSheet::THROWING_STONE, "image is THROWING_STONE");
    check(s.hitSound_.isEmpty(), "hitSound stays empty (Assets not ported)");

    // Inherited from MissileWeapon's initializer.
    check(s.stackable, "stackable = true");
    checkEq(s.quantity(), 3, "default quantity 3");
    checkEq(s.defaultQuantity(), 3, "defaultQuantity() = 3");
    check(s.usesTargeting, "usesTargeting = true");
    check(s.defaultAction().equals(spdn::items::Item::AC_THROW),
          "default action is THROW");
    checkNear(s.durabilityLeft(), 100.0f, "durability starts at max");

    // baseUses is the value the durability formula actually reads:
    // usages = 5 * 1.5^0 = 5, per use = 100/5 + 0.001.
    checkNear(s.durabilityPerUse(), 100.0f / 5.0f + 0.001f,
              "durabilityPerUse uses baseUses 5");
}

// ---------------------------------------------------------------------------
// value(): Math.round(super.value()/2f)
// ---------------------------------------------------------------------------
void testValue() {
    StoneFixture s;

    // MissileWeapon::value() = 5 * tier * quantity = 15 at the defaults.
    checkEq(s.baseValue(), 15, "MissileWeapon value = 5*tier*quantity");
    // Math.round(15/2f) = Math.round(7.5) = 8, not 15/2 = 7.
    checkEq(s.value(), 8, "half of 15 rounds 7.5 up to 8");
    checkEq(s.value(),
            spd::Math::round(static_cast<float>(s.baseValue()) / 2.0f),
            "value is round(super.value()/2f)");

    s.quantity(1);
    checkEq(s.baseValue(), 5, "base value at quantity 1");
    checkEq(s.value(), 3, "2.5 rounds up to 3");

    s.quantity(2);
    checkEq(s.baseValue(), 10, "base value at quantity 2");
    checkEq(s.value(), 5, "10/2 = 5 exactly");

    s.quantity(3);
    s.level(2);
    checkEq(s.value(), 8, "level is ignored while unknown");
    s.levelKnown = true;
    checkEq(s.baseValue(), 45, "base value at +2 (15 * 3)");
    checkEq(s.value(), 23, "22.5 rounds up to 23");

    s.cursed = true;
    s.cursedKnown = true;
    // MissileWeapon halves the int price first (15/2 = 7), then scales by
    // level: 7 * 3 = 21.
    checkEq(s.baseValue(), 21, "cursed base value at +2");
    checkEq(s.value(), 11, "10.5 rounds up to 11");

    // A fresh cursed stone: base 7 -> 3.5 -> 4.
    StoneFixture t;
    t.cursed = true;
    t.cursedKnown = true;
    checkEq(t.baseValue(), 7, "cursed base value 15/2 = 7");
    checkEq(t.value(), 4, "3.5 rounds up to 4");
}

// ---------------------------------------------------------------------------
// Class identity and registry
// ---------------------------------------------------------------------------
void testIdentity() {
    missiles::ThrowingStone s;
    check(std::strcmp(s.javaClassName(), kName) == 0, "javaClassName");
    check(s.isInstanceOf(kName), "isInstanceOf(ThrowingStone)");
    check(s.isInstanceOf(kMissileWeapon), "isInstanceOf(MissileWeapon)");
    check(s.isInstanceOf(kWeapon), "isInstanceOf(Weapon)");
    check(!s.isInstanceOf(kDart), "not a Dart");
    check(s.messageClass() != nullptr &&
              std::strcmp(s.messageClass()->name, kName) == 0,
          "messageClass name");

    check(spd::findClass(kName) != nullptr, "registry resolves ThrowingStone");
    spd::Bundlable* const raw = spd::newInstance(kName);
    check(raw != nullptr, "newInstance constructs ThrowingStone");
    if (raw != nullptr) {
        const spd::Ref<missiles::ThrowingStone> made(
            static_cast<missiles::ThrowingStone*>(raw));
        checkEq(made->tier, 1, "registry-built tier");
        checkEq(made->quantity(), 3, "registry-built quantity");
        checkEq(made->value(), 8, "registry-built value");
    }
}

// ---------------------------------------------------------------------------
// Save format
// ---------------------------------------------------------------------------
void testBundle() {
    StoneFixture s;
    s.level(2);
    s.levelKnown = true;
    s.augment = weapon::Weapon::Augment::SPEED;
    s.setDurability_(42.5f);
    s.spawnedForEffect = true;
    s.extraThrownLeft = true;
    s.setID = 1234567890123LL;

    spd::Bundle saved;
    s.storeInBundle(saved);
    const std::vector<std::string> wantKeys = {
        "quantity",            "level",              "levelKnown",
        "cursed",              "cursedKnown",        "kept_lost",
        "uses_left_to_id",     "available_uses",     "enchant_hardened",
        "curse_infusion_bonus", "mastery_potion_bonus", "augment",
        "set_id",              "spawned",            "durability",
        "extra_left"};
    check(saved.getKeys() == wantKeys,
          "save key order is Item+Weapon+MissileWeapon (no new state)");

    saved.putString("__className", kName);
    spd::Bundle parent;
    parent.putBundle("it", saved);
    spd::Bundlable* const raw = parent.get("it");
    check(raw != nullptr, "Bundle.get restores through the registry");
    if (raw != nullptr) {
        const spd::Ref<missiles::ThrowingStone> restored(
            static_cast<missiles::ThrowingStone*>(raw));
        check(std::strcmp(restored->javaClassName(), kName) == 0,
              "restored class");
        checkEq(restored->level(), 2, "restored level");
        check(restored->levelKnown, "restored levelKnown");
        check(restored->augment == weapon::Weapon::Augment::SPEED,
              "restored augment");
        checkEq(restored->setID, 1234567890123LL, "restored setID");
        check(restored->spawnedForEffect, "restored spawnedForEffect");
        check(restored->extraThrownLeft, "restored extraThrownLeft");
        checkNear(restored->durabilityLeft(), 42.5f, "restored durability");
        checkEq(restored->tier, 1, "constructor re-applies tier");
        checkEq(restored->value(), 23, "restored value is still halved");
    }
}

}  // namespace

int main() {
    testInitializer();
    testValue();
    testIdentity();
    testBundle();

    if (g_failures == 0) {
        std::printf("test_throwing_stone: all %d checks passed\n", g_checks);
        return 0;
    }
    std::fprintf(stderr, "test_throwing_stone: %d of %d checks FAILED\n",
                 g_failures, g_checks);
    return 1;
}
