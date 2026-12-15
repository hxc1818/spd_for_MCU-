// Wave 31B armour test: the seven class/hero armours
// (ClassArmor and its six concrete subclasses) plus ClassArmor$Charger.
//
// WHAT THIS PINS:
//   * identity seams for all seven classes: the JVM binary name, the
//     isInstanceOf chain (ClassArmor -> Armor -> EquipableItem -> Item) and the
//     Messages chain head.
//   * ClassArmor's instance state from ClassArmor.java:56-69: levelKnown and
//     cursedKnown true, the ABILITY default action, bones false, tier 5 and
//     value() == 0.
//   * status()'s "%.0f%%" charge display (Math.floor, so 12.7 shows "12%").
//   * actions(): TRANSFER always, ABILITY only while equipped.
//   * ClassArmor.upgrade(Hero, Armor) for all six hero classes: the concrete
//     subclass chosen by heroClass and the copied tier/level/augment/flags,
//     plus the identify branch and charge = 50.
//   * the save pair: ClassArmor adds "armortier" and "charge" after the
//     Item+Armor keys, and restoreFromBundle reads them back.
//   * Charger: its own identity seams, attachTo() on a hero, and its registry
//     entry (a non-static inner class, so no generated stub can collide).
//   * desc()'s no-ability suffix when the armor is in the hero's belongings.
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
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClassArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClericArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/DuelistArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/HuntressArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/LeatherArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/MageArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/MailArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/PlateArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/RogueArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ScaleArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/WarriorArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace armor = spdn::items::armor;
namespace hero = spdn::actors::hero;

const char* const kArmor =
    "com.shatteredpixel.shatteredpixeldungeon.items.armor.Armor";
const char* const kClassArmor =
    "com.shatteredpixel.shatteredpixeldungeon.items.armor.ClassArmor";
const char* const kCharger =
    "com.shatteredpixel.shatteredpixeldungeon.items.armor.ClassArmor$Charger";
const char* const kEquipableItem =
    "com.shatteredpixel.shatteredpixeldungeon.items.EquipableItem";
const char* const kItem =
    "com.shatteredpixel.shatteredpixeldungeon.items.Item";
const char* const kBuff =
    "com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Buff";

const char* const kWarriorArmor =
    "com.shatteredpixel.shatteredpixeldungeon.items.armor.WarriorArmor";
const char* const kMageArmor =
    "com.shatteredpixel.shatteredpixeldungeon.items.armor.MageArmor";
const char* const kRogueArmor =
    "com.shatteredpixel.shatteredpixeldungeon.items.armor.RogueArmor";
const char* const kHuntressArmor =
    "com.shatteredpixel.shatteredpixeldungeon.items.armor.HuntressArmor";
const char* const kDuelistArmor =
    "com.shatteredpixel.shatteredpixeldungeon.items.armor.DuelistArmor";
const char* const kClericArmor =
    "com.shatteredpixel.shatteredpixeldungeon.items.armor.ClericArmor";

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const std::string& what) {
    ++g_checks;
    if (!ok) {
        std::fprintf(stderr, "FAIL: %s\n", what.c_str());
        ++g_failures;
    }
}

void checkEq(long long got, long long want, const std::string& what) {
    ++g_checks;
    if (got != want) {
        std::fprintf(stderr, "FAIL: %s (got %lld, want %lld)\n", what.c_str(),
                     got, want);
        ++g_failures;
    }
}

void checkFloat(float got, float want, const std::string& what) {
    ++g_checks;
    if (std::fabs(got - want) > 1e-6f) {
        std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what.c_str(),
                     static_cast<double>(got), static_cast<double>(want));
        ++g_failures;
    }
}

// A Ref to the hero installed in Dungeon::hero, restored on scope exit (the
// wave trap tests' pattern).
struct HeroScope {
    spd::Ref<hero::Hero> hero;
    spd::Ref<hero::Hero> old;

    explicit HeroScope(spd::Ref<hero::Hero> h)
        : hero(std::move(h)), old(spdn::Dungeon::hero) {
        spdn::Dungeon::hero = hero;
    }
    ~HeroScope() { spdn::Dungeon::hero = old; }

    hero::Hero* get() const { return hero.get(); }
};

void testIdentity(armor::ClassArmor& a, const char* binary) {
    const std::string ctx = binary;
    check(std::strcmp(a.javaClassName(), binary) == 0, ctx + ": javaClassName");
    check(a.isInstanceOf(kClassArmor), ctx + ": isInstanceOf(ClassArmor)");
    check(a.isInstanceOf(kArmor), ctx + ": isInstanceOf(Armor)");
    check(a.isInstanceOf(kEquipableItem), ctx + ": isInstanceOf(EquipableItem)");
    check(a.isInstanceOf(kItem), ctx + ": isInstanceOf(Item)");
    check(a.messageClass() != nullptr &&
              std::strcmp(a.messageClass()->name, binary) == 0,
          ctx + ": messageClass name");
}

void testState() {
    armor::WarriorArmor a;
    check(a.levelKnown, "ClassArmor: levelKnown = true");
    check(a.cursedKnown, "ClassArmor: cursedKnown = true");
    check(!a.bones, "ClassArmor: bones = false");
    check(a.defaultAction().equals("ABILITY"), "ClassArmor: default ABILITY");
    checkEq(a.tier, 5, "ClassArmor: super(5)");
    checkEq(a.value(), 0, "ClassArmor: value() == 0");
}

void testStatus() {
    armor::WarriorArmor a;
    check(a.status().equals("0%"), "status: 0%");
    a.charge = 12.7f;
    check(a.status().equals("12%"), "status floors the charge (12.7 -> 12%)");
    a.charge = 100.0f;
    check(a.status().equals("100%"), "status: 100%");
}

void testActions() {
    const spd::Ref<hero::Hero> h = spd::makeRef<hero::Hero>();
    const spd::Ref<armor::WarriorArmor> a =
        spd::makeRef<armor::WarriorArmor>();

    spd::ArrayList<spd::String> unequipped = a->actions(h.get());
    check(unequipped.contains(spd::String("TRANSFER")),
          "actions: TRANSFER always");
    check(!unequipped.contains(spd::String("ABILITY")),
          "actions: no ABILITY while unequipped");

    h->belongings.armor_ = a;
    spd::ArrayList<spd::String> equipped = a->actions(h.get());
    check(equipped.contains(spd::String("TRANSFER")),
          "actions: TRANSFER while equipped");
    check(equipped.contains(spd::String("ABILITY")),
          "actions: ABILITY while equipped");
}

void testSave() {
    const spd::Ref<armor::WarriorArmor> a =
        spd::makeRef<armor::WarriorArmor>();
    a->tier = 4;
    a->level(3);
    a->charge = 37.5f;

    spd::Bundle saved;
    a->storeInBundle(saved);

    const std::vector<std::string> wantKeys = {
        "quantity",            "level",
        "levelKnown",          "cursed",
        "cursedKnown",         "kept_lost",
        "uses_left_to_id",     "available_uses",
        "glyph_hardened",      "curse_infusion_bonus",
        "mastery_potion_bonus", "augment",
        "armortier",           "charge"};
    check(saved.getKeys() == wantKeys,
          "save: Item+Armor keys, then armortier and charge");

    const spd::Ref<armor::WarriorArmor> b =
        spd::makeRef<armor::WarriorArmor>();
    b->restoreFromBundle(saved);
    checkEq(b->tier, 4, "restore: armortier");
    checkFloat(b->charge, 37.5f, "restore: charge");
    checkEq(b->level(), 3, "restore: level");
}

void testUpgrade() {
    const spd::Ref<hero::Hero> h = spd::makeRef<hero::Hero>();

    const hero::HeroClass classes[] = {
        hero::HeroClass::WARRIOR, hero::HeroClass::MAGE,
        hero::HeroClass::ROGUE,   hero::HeroClass::HUNTRESS,
        hero::HeroClass::DUELIST, hero::HeroClass::CLERIC};
    const char* const names[] = {kWarriorArmor, kMageArmor,  kRogueArmor,
                                 kHuntressArmor, kDuelistArmor,
                                 kClericArmor};

    for (int i = 0; i < 6; ++i) {
        h->heroClass = classes[i];
        const spd::Ref<armor::LeatherArmor> src =
            spd::makeRef<armor::LeatherArmor>();
        src->tier = 4;
        src->level(2);
        src->augment = armor::Armor::Augment::EVASION;
        src->cursed = true;
        src->glyphHardened = true;
        src->masteryPotionBonus = true;

        const spd::Ref<armor::ClassArmor> made =
            armor::ClassArmor::upgrade(*h, *src);
        const std::string ctx = std::string("upgrade: ") + names[i];
        check(std::strcmp(made->javaClassName(), names[i]) == 0, ctx);
        checkEq(made->tier, 4, ctx + " tier");
        checkEq(made->trueLevel(), 2, ctx + " level");
        check(made->augment == armor::Armor::Augment::EVASION,
              ctx + " augment");
        check(made->cursed, ctx + " cursed");
        check(made->glyphHardened, ctx + " glyphHardened");
        check(made->masteryPotionBonus, ctx + " masteryPotionBonus");
        checkFloat(made->charge, 50.0f, ctx + " charge");
        // src was not identified: levelKnown follows it, cursedKnown becomes
        // true (ClassArmor.java:134-139).
        check(!made->levelKnown, ctx + " levelKnown");
        check(made->cursedKnown, ctx + " cursedKnown");

        src->levelKnown = true;
        src->cursedKnown = true;
        const spd::Ref<armor::ClassArmor> identified =
            armor::ClassArmor::upgrade(*h, *src);
        check(identified->isIdentified(), ctx + " identify branch");
    }
}

void testCharger() {
    const spd::Ref<hero::Hero> h = spd::makeRef<hero::Hero>();
    const spd::Ref<armor::WarriorArmor> a =
        spd::makeRef<armor::WarriorArmor>();
    const spd::Ref<armor::ClassArmor::Charger> c =
        spd::makeRef<armor::ClassArmor::Charger>();
    c->armor_ = a.get();

    check(std::strcmp(c->javaClassName(), kCharger) == 0,
          "Charger: javaClassName");
    check(c->isInstanceOf(kBuff), "Charger: isInstanceOf(Buff)");
    check(c->messageClass() != nullptr &&
              std::strcmp(c->messageClass()->name, kCharger) == 0,
          "Charger: messageClass name");

    check(c->attachTo(*h), "Charger: attachTo(hero)");
    check(c->target == h.get(), "Charger: target is the hero after attach");

    // Its registration is ours (Java's registry skips non-static member
    // classes, so no generated stub can collide with this name).
    check(spd::findClass(kCharger) != nullptr,
          "Charger: registered in the class registry");
}

void testDesc() {
    const spd::Ref<hero::Hero> h = spd::makeRef<hero::Hero>();
    const spd::Ref<armor::WarriorArmor> a =
        spd::makeRef<armor::WarriorArmor>();

    // Not in the hero's belongings: plain Item.desc().
    check(a->desc().equals(a->Item::desc()), "desc: unchanged outside bags");

    HeroScope scope(h);
    h->belongings.armor_ = a;
    const spd::String noAbility =
        spdn::messages::Messages::get(a->messageClass(), "no_ability");
    const spd::String expected =
        a->Item::desc() + "\n\n_" + noAbility + "_";
    check(a->desc().equals(expected), "desc: no-ability suffix when worn");
}

}  // namespace

int main() {
    // spd_core is a STATIC library: constructing each class pulls its TU (and
    // its SPD_REGISTER_CLASS initializer) into the link.
    {
        armor::WarriorArmor warrior;
        armor::MageArmor mage;
        armor::RogueArmor rogue;
        armor::HuntressArmor huntress;
        armor::DuelistArmor duelist;
        armor::ClericArmor cleric;
        (void)warrior;
        (void)mage;
        (void)rogue;
        (void)huntress;
        (void)duelist;
        (void)cleric;

        testIdentity(warrior, kWarriorArmor);
        testIdentity(mage, kMageArmor);
        testIdentity(rogue, kRogueArmor);
        testIdentity(huntress, kHuntressArmor);
        testIdentity(duelist, kDuelistArmor);
        testIdentity(cleric, kClericArmor);
    }

    testState();
    testStatus();
    testActions();
    testSave();
    testUpgrade();
    testCharger();
    testDesc();

    if (g_failures == 0) {
        std::printf("test_wave31_armor: all %d checks passed\n", g_checks);
        return 0;
    }
    std::fprintf(stderr, "test_wave31_armor: %d of %d checks FAILED\n",
                 g_failures, g_checks);
    return 1;
}
