// Unit tests for the hand-ported SpiritBow and its inner SpiritArrow
// (src/game/.../items/weapon/SpiritBow.{h,cpp}).
//
// WHAT THIS PINS: the item initialiser (SHOOT default action, targeting,
// unique, no bones), the SHOOT action list, the real Messages keys (name,
// desc, prompt, ac_shoot and the formatted stats template), the tier-1 STR
// formula, level()/buffedLvl()/isUpgradable() with and without a hero
// (including the curse-infusion bonus), the fully real sniper-special
// baseDelay() table, the SpiritArrow initialiser (setID = 0 and the
// defaultQuantity dispatch fix), its empty action list / null default action,
// split() null, STRReq delegation, the DAMAGE-augment infinite accuracy,
// hasEnchant delegation to the bow, the class identity and Messages chains,
// and a Bundle round trip through the class registry.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/SpiritBow.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/MissileWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace weapon = spdn::items::weapon;

const char* const kName =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.SpiritBow";
const char* const kArrowName =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon."
    "SpiritBow$SpiritArrow";
const char* const kWeapon =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.Weapon";
const char* const kKindOfWeapon =
    "com.shatteredpixel.shatteredpixeldungeon.items.KindOfWeapon";
const char* const kEquipableItem =
    "com.shatteredpixel.shatteredpixeldungeon.items.EquipableItem";
const char* const kItem =
    "com.shatteredpixel.shatteredpixeldungeon.items.Item";
const char* const kMissileWeapon =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
    "MissileWeapon";
const char* const kTestCharName = "com.testspiritbow.TestChar";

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

void checkStr(const spd::String& got, const char* want, const char* what) {
    ++g_checks;
    if (!got.equals(want)) {
        std::fprintf(stderr, "FAIL: %s\n  got  \"%s\"\n  want \"%s\"\n", what,
                     got.c_str(), want);
        ++g_failures;
    }
}

// A concrete Char for the non-hero branches: Char implements act() and the
// Bundle hooks; only javaClassName() stays pure. act() is overridden to a
// no-op like the other test fixtures (this one is never scheduled).
class TestChar : public spdn::actors::Char {
public:
    const char* javaClassName() const override { return kTestCharName; }
    bool act() override { return false; }
};

// ---------------------------------------------------------------------------
// Construction and Java fields
// ---------------------------------------------------------------------------
void testConstruction() {
    weapon::SpiritBow bow;
    check(bow.unique, "unique = true");
    check(!bow.bones, "bones = false");
    check(bow.usesTargeting, "usesTargeting = true");
    checkStr(bow.defaultAction(), "SHOOT", "default action is SHOOT");
    checkEq(bow.image(), spd::game::com::shatteredpixel::shatteredpixeldungeon::sprites::ItemSpriteSheet::SPIRIT_BOW, "image is SPIRIT_BOW");
    check(!bow.sniperSpecial, "sniperSpecial starts false");
    checkNear(bow.sniperSpecialBonusDamage, 0.0f,
              "sniperSpecialBonusDamage starts 0");
    check(!bow.isUpgradable(), "not upgradable");

    // actions(): DROP/THROW from Item, SHOOT added, EQUIP removed.
    const spd::ArrayList<spd::String> actions = bow.actions(nullptr);
    check(actions.contains(spd::String(spdn::items::Item::AC_DROP)),
          "actions contain DROP");
    check(actions.contains(spd::String(spdn::items::Item::AC_THROW)),
          "actions contain THROW");
    check(actions.contains(spd::String(weapon::SpiritBow::AC_SHOOT)),
          "actions contain SHOOT");
    check(!actions.contains(
              spd::String(spdn::items::EquipableItem::AC_EQUIP)),
          "actions drop EQUIP");
}

// ---------------------------------------------------------------------------
// Messages text
// ---------------------------------------------------------------------------
void testMessages() {
    weapon::SpiritBow bow;

    checkStr(bow.name(), "spirit bow", "name");
    checkStr(bow.desc(),
             "A bow made out of ancient magical wood. The bow's string and "
             "etchings glow with a pale blue light. When the string is pulled "
             "this bow will conjure a magical arrow which can be fired at an "
             "enemy.",
             "desc");
    checkStr(spdn::messages::Messages::get(bow.messageClass(), "prompt"),
             "Choose a target", "prompt");
    checkStr(spdn::messages::Messages::get(bow.messageClass(), "ac_shoot"),
             "SHOOT", "ac_shoot");

    // The stats template, formatted directly: info() itself aborts at min().
    checkStr(spdn::messages::Messages::get(bow.messageClass(), "stats", 1, 6,
                                           10),
             "The bow cannot be directly upgraded, but will instead steadily "
             "grow stronger as you level up. At your current level, arrows "
             "shot from the bow will deal _1-6 damage_ and require _10 "
             "strength_ to use properly.",
             "stats template");
}

// ---------------------------------------------------------------------------
// Stats
// ---------------------------------------------------------------------------
void testStats() {
    weapon::SpiritBow bow;

    // STRReq(int) = Weapon::STRReq(1, lvl) for tier 1.
    checkEq(bow.STRReq(0), 10, "STRReq(0)");
    checkEq(bow.STRReq(3), 8, "STRReq(3)");
    checkEq(bow.STRReq(6), 7, "STRReq(6)");

    // No hero: level() is Java's 0 branch.
    checkEq(bow.level(), 0, "level() with no hero");
    checkEq(bow.buffedLvl(), 0, "buffedLvl() with no hero");
    checkEq(bow.STRReq(), 10, "STRReq() at level 0");

    // baseDelay(): the sniper-special table is fully representable.
    checkNear(bow.baseDelay(nullptr), 1.0f,
              "baseDelay = augment.delayFactor(DLY) without sniper special");
    bow.sniperSpecial = true;
    bow.augment = weapon::Weapon::Augment::NONE;
    checkNear(bow.baseDelay(nullptr), 0.0f, "sniper NONE delay 0");
    bow.augment = weapon::Weapon::Augment::SPEED;
    checkNear(bow.baseDelay(nullptr), 1.0f, "sniper SPEED delay 1");
    bow.augment = weapon::Weapon::Augment::DAMAGE;
    checkNear(bow.baseDelay(nullptr), 2.0f, "sniper DAMAGE delay 2");
    bow.sniperSpecial = false;
    bow.augment = weapon::Weapon::Augment::NONE;
}

// ---------------------------------------------------------------------------
// level() with a hero (the curse-infusion bonus)
// ---------------------------------------------------------------------------
void testLevelWithHero() {
    weapon::SpiritBow bow;
    spd::Ref<spdn::actors::hero::Hero> hero =
        spd::makeRef<spdn::actors::hero::Hero>();
    hero->lvl = 10;
    spdn::Dungeon::hero = hero;

    checkEq(bow.level(), 2, "level() = hero.lvl/5");
    checkEq(bow.buffedLvl(), 2, "buffedLvl() ignores buffs");
    checkEq(bow.STRReq(), 9, "STRReq() at hero level 10");

    bow.curseInfusionBonus = true;
    checkEq(bow.level(), 3, "curse infusion: 2 += 1 + 2/6");
    checkEq(bow.STRReq(), 8, "STRReq() with the curse-infusion bonus");

    hero->lvl = 30;
    checkEq(bow.level(), 8, "hero level 30: 6 += 1 + 6/6");

    bow.curseInfusionBonus = false;
    checkEq(bow.level(), 6, "hero level 30 without infusion");

    spdn::Dungeon::hero = nullptr;
}

// ---------------------------------------------------------------------------
// SpiritArrow
// ---------------------------------------------------------------------------
void testSpiritArrow() {
    weapon::SpiritBow bow;
    weapon::SpiritBow::SpiritArrow arrow = bow.knockArrow();

    check(std::strcmp(arrow.javaClassName(), kArrowName) == 0,
          "arrow javaClassName");
    check(arrow.isInstanceOf(kArrowName), "arrow isInstanceOf(SpiritArrow)");
    check(arrow.isInstanceOf(kMissileWeapon), "arrow is a MissileWeapon");
    check(arrow.isInstanceOf(kWeapon), "arrow is a Weapon");
    check(!arrow.isInstanceOf(kName), "arrow is not a SpiritBow");

    check(arrow.messageClass() != nullptr &&
              std::strcmp(arrow.messageClass()->name, kArrowName) == 0,
          "arrow messageClass name");
    check(arrow.messageClass()->superclass != nullptr &&
              std::strcmp(arrow.messageClass()->superclass->name,
                          kMissileWeapon) == 0,
          "arrow messageClass chain starts at MissileWeapon");

    // MissileWeapon's initialiser, then the arrow's own: quantity 1 (the
    // virtual defaultQuantity dispatch) and setID 0.
    check(arrow.stackable, "arrow stackable");
    check(arrow.bones, "arrow bones");
    check(arrow.usesTargeting, "arrow uses targeting");
    checkEq(arrow.defaultQuantity(), 1, "arrow defaultQuantity 1");
    checkEq(arrow.quantity(), 1, "arrow quantity 1 (dispatch fix)");
    checkEq(arrow.setID, 0, "arrow setID 0");
    checkEq(arrow.tier, 0, "arrow tier 0");
    checkNear(arrow.durabilityLeft(), 100.0f, "arrow durability starts at max");
    check(arrow.parent == nullptr, "arrow parent starts null");
    check(arrow.defaultAction().isEmpty(),
          "arrow default action is empty (Java null)");
    check(arrow.actions(nullptr).isEmpty(), "arrow has no actions");
    check(arrow.split(1) == nullptr, "arrow split returns null");

    // STRReq(int) delegates to the outer bow (Java ignores the parameter).
    checkEq(arrow.STRReq(0), bow.STRReq(), "arrow STRReq(0) delegates");
    checkEq(arrow.STRReq(9), bow.STRReq(), "arrow STRReq(9) delegates");
    checkEq(arrow.STRReq(), bow.STRReq(), "arrow STRReq() delegates");

    // hasEnchant() delegates to the bow; a plain Char is not the hero and has
    // no enchantment-bearing buffs, so the answer is false.
    TestChar ch;
    check(!arrow.hasEnchant("com.testspiritbow.NoSuchEnchantment", &ch),
          "arrow hasEnchant delegates (false)");

    // DAMAGE augment + sniper special: infinite accuracy, returned before
    // MissileWeapon::accuracyFactor runs.
    bow.sniperSpecial = true;
    bow.augment = weapon::Weapon::Augment::DAMAGE;
    const float acc = arrow.accuracyFactor(nullptr, nullptr);
    check(std::isinf(acc) && acc > 0.0f,
          "sniper DAMAGE accuracy is +infinity");
    bow.sniperSpecial = false;
    bow.augment = weapon::Weapon::Augment::NONE;

    // SpiritArrow is a non-static inner class: Java's Bundle refuses it, so
    // the registry must not know it.
    check(spd::findClass(kArrowName) == nullptr,
          "SpiritArrow is not registered (non-static inner class)");
}

// ---------------------------------------------------------------------------
// Class identity and registry
// ---------------------------------------------------------------------------
void testIdentity() {
    weapon::SpiritBow bow;
    check(std::strcmp(bow.javaClassName(), kName) == 0, "javaClassName");
    check(bow.isInstanceOf(kName), "isInstanceOf(SpiritBow)");
    check(bow.isInstanceOf(kWeapon), "isInstanceOf(Weapon)");
    check(bow.isInstanceOf(kKindOfWeapon), "isInstanceOf(KindOfWeapon)");
    check(bow.isInstanceOf(kEquipableItem), "isInstanceOf(EquipableItem)");
    check(bow.isInstanceOf(kItem), "isInstanceOf(Item)");
    check(!bow.isInstanceOf(kMissileWeapon), "SpiritBow is not a MissileWeapon");

    // The full Java superclass chain, as the Messages seam stores it.
    const spdn::messages::MessageClass* mc = bow.messageClass();
    check(mc != nullptr && std::strcmp(mc->name, kName) == 0,
          "messageClass name");
    const char* const wantChain[] = {kWeapon, kKindOfWeapon, kEquipableItem,
                                    kItem, "java.lang.Object"};
    bool chainOk = true;
    for (const char* want : wantChain) {
        if (mc == nullptr || mc->superclass == nullptr) {
            chainOk = false;
            break;
        }
        mc = mc->superclass;
        chainOk = chainOk && std::strcmp(mc->name, want) == 0;
    }
    check(chainOk, "messageClass chain is SpiritBow->Weapon->...->Object");
    check(mc != nullptr && mc->superclass == nullptr,
          "messageClass chain ends at Object");

    check(spd::findClass(kName) != nullptr,
          "registry resolves SpiritBow");
    spd::Bundlable* const raw = spd::newInstance(kName);
    check(raw != nullptr, "newInstance constructs SpiritBow");
    if (raw != nullptr) {
        const spd::Ref<weapon::SpiritBow> made(
            static_cast<weapon::SpiritBow*>(raw));
        check(made->unique, "registry-built unique");
        check(!made->bones, "registry-built bones false");
        check(made->usesTargeting, "registry-built usesTargeting");
    }
}

// ---------------------------------------------------------------------------
// Save format
// ---------------------------------------------------------------------------
void testBundle() {
    weapon::SpiritBow bow;
    bow.level(2);
    bow.levelKnown = true;
    bow.augment = weapon::Weapon::Augment::SPEED;

    spd::Bundle saved;
    bow.storeInBundle(saved);
    const std::vector<std::string> wantKeys = {
        "quantity",          "level",            "levelKnown",
        "cursed",            "cursedKnown",      "kept_lost",
        "uses_left_to_id",   "available_uses",   "enchant_hardened",
        "curse_infusion_bonus", "mastery_potion_bonus", "augment"};
    check(saved.getKeys() == wantKeys,
          "save key order is Item+Weapon's (SpiritBow adds no state)");

    saved.putString("__className", kName);
    spd::Bundle parent;
    parent.putBundle("it", saved);
    spd::Bundlable* const raw = parent.get("it");
    check(raw != nullptr, "Bundle.get restores through the registry");
    if (raw != nullptr) {
        const spd::Ref<weapon::SpiritBow> restored(
            static_cast<weapon::SpiritBow*>(raw));
        check(std::strcmp(restored->javaClassName(), kName) == 0,
              "restored class");
        checkEq(restored->trueLevel(), 2, "restored level");
        check(restored->levelKnown, "restored levelKnown");
        check(restored->augment == weapon::Weapon::Augment::SPEED,
              "restored augment");
        check(restored->unique, "restored unique");
        check(!restored->bones, "restored bones false");
        check(restored->usesTargeting, "restored usesTargeting");
        checkEq(restored->level(), 0, "restored level() with no hero");
    }
}

}  // namespace

int main() {
    testConstruction();
    testMessages();
    testStats();
    testLevelWithHero();
    testSpiritArrow();
    testIdentity();
    testBundle();

    if (g_failures == 0) {
        std::printf("test_spirit_bow: all %d checks passed\n", g_checks);
        return 0;
    }
    std::fprintf(stderr, "test_spirit_bow: %d of %d checks FAILED\n",
                 g_failures, g_checks);
    return 1;
}
