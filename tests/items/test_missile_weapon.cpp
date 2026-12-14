// Unit tests for the hand-ported MissileWeapon base class
// (src/game/.../items/weapon/missiles/MissileWeapon.{h,cpp}).
//
// WHAT THIS PINS: the initialiser block (stackable/bones/THROW/targeting/
// quantity), the Java usesToID() dispatch fix (10 left, 5 available), min/max
// and STRReq formulas, durability bookkeeping (durabilityPerUse with level,
// holster, augment, rounding off, the 100-use cutoff; repair/damage clamps),
// the damage roll staying inside the augment-scaled range, actions() dropping
// EQUIP, status() always showing quantity, value(), merge/split durability and
// parent bookkeeping, and the MissileWeapon save format (key order, registry
// round trip, pre-3.2 fallback).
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
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace missiles = spdn::items::weapon::missiles;
namespace weapon = spdn::items::weapon;

const char* const kTestName = "com.testmissiles.TestMissile";
const char* const kMissileWeapon =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.MissileWeapon";
const char* const kPlaceHolder =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
    "MissileWeapon$PlaceHolder";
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

// A concrete missile for the base class: the fixture's own Java name is what
// the registry stores, and its MessageClass chain still starts at
// MissileWeapon (no baked text exists for a test class).
class TestMissile : public missiles::MissileWeapon {
public:
    const char* javaClassName() const override { return kTestName; }
    bool isInstanceOf(const char* javaClassName) const override {
        return std::strcmp(javaClassName, kTestName) == 0 ||
               missiles::MissileWeapon::isInstanceOf(javaClassName);
    }

    // Protected-state seams for the checks.
    bool sticky_() const { return sticky; }
    float baseUses_() const { return baseUses; }
    void setBaseUses_(float v) { baseUses = v; }
    float durability_() const { return durability; }
    void setDurability_(float v) { durability = v; }
    float usesLeftToID_() const { return usesLeftToID; }
    float availableUsesToID_() const { return availableUsesToID; }
    bool useRounding_() const { return useRoundingInDurabilityCalc; }
    void setUseRounding_(bool v) { useRoundingInDurabilityCalc = v; }
};

const bool kRegisteredTestMissile = SPD_REGISTER_CLASS(kTestName, TestMissile);

// ---------------------------------------------------------------------------
// Construction
// ---------------------------------------------------------------------------
void testConstruction() {
    TestMissile w;
    check(w.stackable, "stackable = true");
    check(w.bones, "bones = true");
    check(w.usesTargeting, "usesTargeting = true");
    check(w.defaultAction().equals(spdn::items::Item::AC_THROW),
          "default action is THROW");
    checkEq(w.quantity(), 3, "default quantity 3");
    checkEq(w.defaultQuantity(), 3, "defaultQuantity()");
    checkEq(w.tier, 0, "tier starts 0");
    checkNear(w.durabilityLeft(), 100.0f, "durability starts at max");
    check(w.sticky_(), "sticky = true");
    checkNear(w.baseUses_(), 8.0f, "baseUses = 8");

    // Java's Weapon initialiser dispatches usesToID() to MissileWeapon's 10.
    checkNear(w.usesLeftToID_(), 10.0f, "usesLeftToID = 10");
    checkNear(w.availableUsesToID_(), 5.0f, "availableUsesToID = 5");

    TestMissile other;
    check(w.setID != 0, "setID initialised");
    check(w.setID != other.setID, "setID differs per instance");
}

// ---------------------------------------------------------------------------
// Stats
// ---------------------------------------------------------------------------
void testStats() {
    TestMissile w;
    w.tier = 2;

    checkEq(w.min(0), 4, "min(0) = 2*tier");
    checkEq(w.min(3), 7, "min(3) = 2*tier + lvl");
    checkEq(w.max(0), 10, "max(0) = 5*tier");
    checkEq(w.max(1), 12, "max(1) = 5*tier + tier*lvl");
    checkEq(w.max(5), 20, "max(5)");

    // No hero in this build: min()/max() are the no-ring branch.
    checkEq(w.min(), 4, "min() with no hero");
    checkEq(w.max(), 10, "max() with no hero");

    // STRReq(lvl) = STRReq(tier, lvl) - 1
    checkEq(w.STRReq(0), 11, "STRReq(0)");
    checkEq(w.STRReq(1), 10, "STRReq(1)");
    checkEq(w.STRReq(3), 9, "STRReq(3)");
    checkEq(w.STRReq(), 11, "STRReq() at level 0");
    w.masteryPotionBonus = true;
    checkEq(w.STRReq(0), 9, "mastery potion -2");

    // buffedLvl() follows the parent stack.
    spd::Ref<TestMissile> parent = spd::makeRef<TestMissile>();
    parent->level(4);
    w.parent = parent;
    checkEq(w.buffedLvl(), 4, "buffedLvl follows parent");
    checkEq(w.min(), 8, "min() uses parent level");
}

// ---------------------------------------------------------------------------
// Durability
// ---------------------------------------------------------------------------
void testDurability() {
    TestMissile w;

    // usages = 8 * 1.5^level, rounded; per use = 100/usages + 0.001
    checkNear(w.durabilityPerUse(), 100.0f / 8.0f + 0.001f, "per use at +0");
    w.level(1);
    checkNear(w.durabilityPerUse(), 100.0f / 12.0f + 0.001f, "per use at +1");
    w.level(7);
    checkNear(w.durabilityPerUse(), 0.0f, "100+ uses means unlimited at +7");
    w.level(0);

    w.holster = true;
    checkNear(w.durabilityPerUse(), 100.0f / 10.0f + 0.001f,
              "holster: 8*1.2 rounds to 10 uses");
    w.holster = false;

    w.augment = weapon::Weapon::Augment::SPEED;
    checkNear(w.durabilityPerUse(), 100.0f / 12.0f + 0.001f,
              "speed augment: 8/(2/3) = 12 uses");
    w.augment = weapon::Weapon::Augment::DAMAGE;
    checkNear(w.durabilityPerUse(), 100.0f / 5.0f + 0.001f,
              "damage augment: 8/(5/3) rounds to 5 uses");
    w.augment = weapon::Weapon::Augment::NONE;

    w.setUseRounding_(false);
    checkNear(w.durabilityPerUse(), 100.0f / 8.0f, "rounding can be disabled");
    w.setUseRounding_(true);

    // repair caps at max, damage never drops below 1.
    w.setDurability_(60.0f);
    w.repair(50.0f);
    checkNear(w.durabilityLeft(), 100.0f, "repair caps at max");
    w.damage(30.0f);
    checkNear(w.durabilityLeft(), 70.0f, "damage subtracts");
    w.damage(1000.0f);
    checkNear(w.durabilityLeft(), 1.0f, "damage cannot break");

    // durabilityPerUse(level) is the level-taking overload.
    checkNear(w.durabilityPerUse(0), 100.0f / 8.0f + 0.001f,
              "durabilityPerUse(int)");
    w.setBaseUses_(16.0f);
    checkNear(w.durabilityPerUse(0), 100.0f / 16.0f + 0.001f,
              "baseUses is used");
}

// ---------------------------------------------------------------------------
// Damage roll
// ---------------------------------------------------------------------------
void testDamageRoll() {
    TestMissile w;
    w.tier = 2;

    bool inRange = true;
    for (int i = 0; i < 200; ++i) {
        const int d = w.damageRoll(nullptr);
        inRange = inRange && d >= w.min() && d <= w.max();
    }
    check(inRange, "damageRoll stays in [min, max]");

    w.augment = weapon::Weapon::Augment::DAMAGE;
    inRange = true;
    for (int i = 0; i < 200; ++i) {
        const int d = w.damageRoll(nullptr);
        inRange = inRange && d >= w.augment.damageFactor(w.min()) &&
                  d <= w.augment.damageFactor(w.max());
    }
    check(inRange, "augmented damageRoll stays in the scaled range");
}

// ---------------------------------------------------------------------------
// Actions, status, value, identity
// ---------------------------------------------------------------------------
void testActionsStatusValue() {
    TestMissile w;
    const spd::ArrayList<spd::String> actions = w.actions(nullptr);
    check(actions.contains(spd::String(spdn::items::Item::AC_DROP)),
          "actions contain DROP");
    check(actions.contains(spd::String(spdn::items::Item::AC_THROW)),
          "actions contain THROW");
    check(!actions.contains(spd::String(spdn::items::EquipableItem::AC_EQUIP)),
          "actions drop EQUIP");

    w.quantity(1);
    check(w.status().equals("1"), "status shows quantity 1");
    w.quantity(3);
    check(w.status().equals("3"), "status shows quantity 3");

    w.tier = 2;
    w.quantity(3);
    checkEq(w.value(), 30, "value = 5*tier*quantity");
    w.level(2);
    checkEq(w.value(), 30, "value ignores level until known");
    w.levelKnown = true;
    checkEq(w.value(), 90, "value at +2");
    w.cursed = true;
    w.cursedKnown = true;
    checkEq(w.value(), 45, "cursed value halves");
}

void testIdentity() {
    TestMissile w;
    check(std::strcmp(w.javaClassName(), kTestName) == 0, "javaClassName");
    check(w.isInstanceOf(kTestName), "isInstanceOf(TestMissile)");
    check(w.isInstanceOf(kMissileWeapon), "isInstanceOf(MissileWeapon)");
    check(w.isInstanceOf(
              "com.shatteredpixel.shatteredpixeldungeon.items.weapon.Weapon"),
          "isInstanceOf(Weapon)");
    check(!w.isInstanceOf(kMeleeWeapon), "not a MeleeWeapon");
    check(w.messageClass() != nullptr &&
              std::strcmp(w.messageClass()->name, kMissileWeapon) == 0,
          "messageClass starts at MissileWeapon");

    check(spd::findClass(kTestName) != nullptr, "registry resolves the fixture");
    spd::Bundlable* const raw = spd::newInstance(kTestName);
    check(raw != nullptr, "newInstance constructs the fixture");
    if (raw != nullptr) {
        const spd::Ref<TestMissile> made(static_cast<TestMissile*>(raw));
        checkEq(made->quantity(), 3, "registry-built quantity");
    }

    missiles::MissileWeapon::PlaceHolder ph;
    check(std::strcmp(ph.javaClassName(), kPlaceHolder) == 0,
          "PlaceHolder javaClassName");
    check(ph.isInstanceOf(kPlaceHolder), "PlaceHolder isInstanceOf itself");
    check(ph.isInstanceOf(kMissileWeapon), "PlaceHolder is a MissileWeapon");
    check(ph.status().isEmpty(), "PlaceHolder status is empty (Java null)");
    check(ph.info().isEmpty(), "PlaceHolder info is empty");
    check(spd::findClass(kPlaceHolder) != nullptr,
          "PlaceHolder is registered");
}

// ---------------------------------------------------------------------------
// Merge / split
// ---------------------------------------------------------------------------
void testMergeAndSplit() {
    spd::Ref<TestMissile> a = spd::makeRef<TestMissile>();
    spd::Ref<TestMissile> b = spd::makeRef<TestMissile>();
    a->setID = 7;
    b->setID = 7;
    a->quantity(1);
    b->quantity(1);
    a->setDurability_(60.0f);
    b->setDurability_(60.0f);
    a->levelKnown = true;

    a->merge(*b);
    checkEq(a->quantity(), 2, "merge adds quantities");
    checkEq(b->quantity(), 0, "merged item is emptied");
    checkNear(a->durability_(), 20.0f, "merge wraps durability");
    check(a->levelKnown, "merge propagates levelKnown");
    check(!a->extraThrownLeft, "merge clears extraThrownLeft");

    // Split through the registry: the copy starts at full durability and
    // points back at the stack it came from.
    spd::Ref<TestMissile> stack = spd::makeRef<TestMissile>();
    stack->setID = 42;
    stack->quantity(3);
    stack->setDurability_(33.0f);
    spd::Ref<spdn::items::Item> split = stack->split(1);
    check(split != nullptr, "split returns a copy");
    if (split != nullptr) {
        TestMissile* const m = static_cast<TestMissile*>(split.get());
        checkEq(stack->quantity(), 2, "split reduces the stack");
        checkEq(m->quantity(), 1, "split copy quantity");
        checkNear(m->durabilityLeft(), 100.0f, "split copy starts at max");
        check(m->parent.get() == stack.get(), "split copy points at parent");
        check(stack->extraThrownLeft && m->extraThrownLeft,
              "both sides know an extra throw is out");
        checkEq(m->setID, 42, "split copy keeps the set id");
    }
}

// ---------------------------------------------------------------------------
// Save format
// ---------------------------------------------------------------------------
void testBundle() {
    TestMissile w;
    w.tier = 2;
    w.level(2);
    w.levelKnown = true;
    w.augment = weapon::Weapon::Augment::SPEED;
    w.setDurability_(42.5f);
    w.spawnedForEffect = true;
    w.extraThrownLeft = true;
    w.setID = 1234567890123LL;

    spd::Bundle saved;
    w.storeInBundle(saved);
    const std::vector<std::string> wantKeys = {
        "quantity",         "level",           "levelKnown",
        "cursed",           "cursedKnown",     "kept_lost",
        "uses_left_to_id",  "available_uses",  "enchant_hardened",
        "curse_infusion_bonus", "mastery_potion_bonus", "augment",
        "set_id",           "spawned",         "durability",
        "extra_left"};
    check(saved.getKeys() == wantKeys,
          "save key order is Item+Weapon+MissileWeapon's");

    saved.putString("__className", kTestName);
    spd::Bundle parent;
    parent.putBundle("it", saved);
    spd::Bundlable* const raw = parent.get("it");
    check(raw != nullptr, "Bundle.get restores through the registry");
    if (raw != nullptr) {
        const spd::Ref<TestMissile> restored(static_cast<TestMissile*>(raw));
        checkEq(restored->setID, 1234567890123LL, "restored setID");
        check(restored->spawnedForEffect, "restored spawnedForEffect");
        checkNear(restored->durabilityLeft(), 42.5f, "restored durability");
        check(restored->extraThrownLeft, "restored extraThrownLeft");
        checkEq(restored->level(), 2, "restored level");
        check(restored->augment == weapon::Weapon::Augment::SPEED,
              "restored augment");
    }

    // pre v3.2.0, level > 0: full quantity.
    TestMissile up;
    up.level(3);
    up.quantity(2);
    spd::Bundle upBundle;
    up.storeInBundle(upBundle);
    upBundle.remove("set_id");
    upBundle.putString("__className", kTestName);
    spd::Bundle upParent;
    upParent.putBundle("it", upBundle);
    spd::Bundlable* const upRaw = upParent.get("it");
    if (upRaw != nullptr) {
        const spd::Ref<TestMissile> restored(static_cast<TestMissile*>(upRaw));
        checkEq(restored->quantity(), 3, "pre-3.2 upgraded stack becomes full");
    } else {
        check(false, "pre-3.2 upgraded restore");
    }

    // pre v3.2.0, level 0: same class shares one set id, and it identifies.
    TestMissile plain;
    spd::Bundle plainBundle;
    plain.storeInBundle(plainBundle);
    plainBundle.remove("set_id");
    plainBundle.putString("__className", kTestName);
    spd::Bundle plainParent;
    plainParent.putBundle("it", plainBundle);
    spd::Bundlable* const plainRaw = plainParent.get("it");
    if (plainRaw != nullptr) {
        const spd::Ref<TestMissile> restored(static_cast<TestMissile*>(plainRaw));
        checkEq(restored->setID, spd::String("TestMissile").hashCode(),
                "pre-3.2 setID is the simple-name hash");
        check(restored->levelKnown && restored->cursedKnown,
              "pre-3.2 stack is identified");
    } else {
        check(false, "pre-3.2 plain restore");
    }
}

}  // namespace

int main() {
    testConstruction();
    testStats();
    testDurability();
    testDamageRoll();
    testActionsStatusValue();
    testIdentity();
    testMergeAndSplit();
    testBundle();

    if (g_failures == 0) {
        std::printf("test_missile_weapon: all %d checks passed\n", g_checks);
        return 0;
    }
    std::fprintf(stderr, "test_missile_weapon: %d of %d checks FAILED\n",
                 g_failures, g_checks);
    return 1;
}
