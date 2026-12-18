// Unit tests for com.shatteredpixel.shatteredpixeldungeon.items.Item.
//
// WHAT THIS PINS:
//  1. Java's field defaults before anything assigns them (:73-101) and the
//     derived predicates (isIdentified, visiblyUpgraded, visiblyCursed,
//     status).
//  2. The Messages surface: name/desc/actionName use the real baked text
//     data, and the MessageClass chain is Item -> java.lang.Object.
//  3. level()/upgrade()/degrade() including the final n-times overloads,
//     which dispatch through the virtual single-step method.
//  4. quantity()/merge()/isSimilar() -- the methods Heap's stacking is built
//     on -- and split()/duplicate(), which go through the class registry.
//  5. The save format key by key, in Java's insertion order, and a full
//     round-trip. Missing keys restore Java's opt* defaults.
//
// NO JAVA GOLDEN: a golden would have to construct a Java Item, which imports
// Dungeon, Hero, the scene/UI and dozens of item classes -- running it in
// isolation is not practical here. The key set, order and values are asserted
// directly against Item.java:580-627 instead, and the Bundle codec itself has
// its own Java golden in tests/bundle.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Dagger.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace items = spdn::items;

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
        std::fprintf(stderr, "FAIL: %s (got \"%s\", want \"%s\")\n", what,
                     got.c_str(), want);
        ++g_failures;
    }
}

void testDefaults() {
    items::Item item;
    checkEq(item.image_, 0, "image default");
    checkEq(item.icon, -1, "icon default");
    check(!item.stackable, "stackable default false");
    checkEq(item.quantity(), 1, "quantity default 1");
    check(!item.dropsDownHeap, "dropsDownHeap default false");
    checkEq(item.level(), 0, "level default 0");
    check(!item.levelKnown, "levelKnown default false");
    check(!item.cursed, "cursed default false");
    check(!item.cursedKnown, "cursedKnown default false");
    check(!item.unique, "unique default false");
    check(!item.keptThoughLostInvent, "keptThoughLostInvent default false");
    check(!item.bones, "bones default false");
    checkEq(item.customNoteID, -1, "customNoteID default -1");
    check(item.defaultAction().empty(), "defaultAction default null/empty");
    check(!item.usesTargeting, "usesTargeting default false");

    check(!item.isIdentified(), "isIdentified false by default");
    check(item.isUpgradable(), "isUpgradable true by default");
    checkEq(item.visiblyUpgraded(), 0, "visiblyUpgraded 0 when unknown");
    check(!item.visiblyCursed(), "visiblyCursed false by default");
    check(item.status().empty(), "status null/empty at quantity 1");
    check(item.keptThroughLostInventory() == false,
          "keptThroughLostInventory mirrors the field");
    checkEq(item.trueLevel(), 0, "trueLevel 0");
    checkEq(item.value(), 0, "base value 0");
    checkEq(item.energyVal(), 0, "base energyVal 0");
    checkEq(item.image(), 0, "image() returns the field");
}

void testMessages() {
    items::Item item;
    // No items.item.name/desc key exists in the Java data, so Java's
    // Messages.get would miss too: NO_TEXT_FOUND is the faithful answer.
    checkStr(item.name(), spdn::messages::Messages::NO_TEXT_FOUND,
             "Item.name has no message key");
    checkStr(item.desc(), spdn::messages::Messages::NO_TEXT_FOUND,
             "Item.desc has no message key");
    checkStr(item.actionName(items::Item::AC_DROP, nullptr), "DROP",
             "actionName(ac_drop)");
    checkStr(item.actionName(items::Item::AC_THROW, nullptr), "THROW",
             "actionName(ac_throw)");

    const spd::ArrayList<spd::String> actions = item.actions(nullptr);
    checkEq(actions.size(), 2, "base actions size");
    checkStr(actions.get(0), "DROP", "base action 0");
    checkStr(actions.get(1), "THROW", "base action 1");

    // Chain: Item -> java.lang.Object.
    const spdn::messages::MessageClass* c = item.messageClass();
    check(c != nullptr, "messageClass non-null");
    check(c->name != nullptr &&
              std::string(c->name) ==
                  "com.shatteredpixel.shatteredpixeldungeon.items.Item",
          "messageClass name is Item");
    check(c->superclass != nullptr &&
              std::string(c->superclass->name) == "java.lang.Object",
          "messageClass superclass is Object");
}

void testLevels() {
    items::Item item;
    item.level(2);
    checkEq(item.level(), 2, "level setter");
    checkEq(item.trueLevel(), 2, "trueLevel follows");

    item.upgrade();
    checkEq(item.level(), 3, "upgrade once");
    item.upgrade(2);
    checkEq(item.level(), 5, "upgrade n");
    item.degrade();
    checkEq(item.level(), 4, "degrade once");
    item.degrade(3);
    checkEq(item.level(), 1, "degrade n");

    item.levelKnown = true;
    checkEq(item.visiblyUpgraded(), 1, "visiblyUpgraded with levelKnown");
    item.buffedVisiblyUpgraded();
    item.cursed = true;
    check(!item.visiblyCursed(), "cursed but not cursedKnown");
    item.cursedKnown = true;
    check(item.visiblyCursed(), "visiblyCursed needs both flags");
    check(item.isIdentified(), "isIdentified = levelKnown && cursedKnown");

    items::Item fresh;
    checkEq(fresh.identify().visiblyUpgraded(), 0,
            "identify sets both known flags");
    check(fresh.isIdentified(), "identify makes it identified");
}

void testQuantityMergeSimilar() {
    items::Item a;
    items::Item b;
    a.quantity(2);
    b.quantity(3);
    check(a.isSimilar(b), "same class is similar");

    a.merge(b);
    checkEq(a.quantity(), 5, "merge sums quantities");
    checkEq(b.quantity(), 0, "merge zeroes the other");

    items::weapon::melee::Dagger dagger;
    check(!a.isSimilar(dagger), "different classes are not similar");

    a.quantity(5);
    spd::Ref<items::Item> split = a.split(2);
    check(split != nullptr, "split succeeded");
    checkEq(split->quantity(), 2, "split quantity");
    checkEq(a.quantity(), 3, "original quantity after split");
    check(a.split(0) == nullptr, "split(0) is null");
    check(a.split(3) == nullptr, "split(quantity) is null");
    check(a.split(4) == nullptr, "split(more than quantity) is null");

    a.level(2);
    a.levelKnown = true;
    a.cursedKnown = true;
    spd::Ref<items::Item> dupe = a.duplicate();
    check(dupe != nullptr, "duplicate succeeded");
    checkEq(dupe->quantity(), 3, "duplicate quantity");
    checkEq(dupe->level(), 2, "duplicate level");
    check(dupe->levelKnown && dupe->cursedKnown, "duplicate flags");
    check(dupe.get() != &a, "duplicate is a new object");

    spd::Ref<items::Item> virt = a.virtualItem();
    check(virt != nullptr, "virtualItem succeeded");
    checkEq(virt->quantity(), 0, "virtualItem quantity 0");
    checkEq(virt->level(), 2, "virtualItem keeps level");
}

void testTitleAndStatus() {
    items::Item item;
    item.quantity(3);
    checkStr(item.status(), "3", "status prints quantity");
    checkStr(item.title(),
             "!!!NO TEXT FOUND!!! x3", "title appends quantity");

    item.levelKnown = true;
    item.level(2);
    checkStr(item.title(),
             "!!!NO TEXT FOUND!!! +2 x3", "title appends level and quantity");

    item.quantity(1);
    check(item.status().empty(), "status empty at quantity 1");
}

void testBundle() {
    items::Item item;
    item.quantity(3);
    item.level(2);
    item.levelKnown = true;
    item.cursed = true;
    item.cursedKnown = true;
    item.keptThoughLostInvent = true;
    item.customNoteID = 77;

    spd::Bundle b;
    item.storeInBundle(b);

    // Java's key order and set: QUANTITY, LEVEL, LEVEL_KNOWN, CURSED,
    // CURSED_KNOWN, KEPT_LOST, CUSTOM_NOTE_ID (quickslotpos is never written,
    // see Item.h).
    const std::vector<std::string> keys = b.getKeys();
    const std::vector<std::string> want = {"quantity", "level",  "levelKnown",
                                           "cursed",   "cursedKnown",
                                           "kept_lost", "custom_note_id"};
    check(keys == want, "Item save keys and order");

    checkEq(b.getInt("quantity"), 3, "saved quantity");
    checkEq(b.getInt("level"), 2, "saved level");
    check(b.getBoolean("levelKnown"), "saved levelKnown");
    check(b.getBoolean("cursed"), "saved cursed");
    check(b.getBoolean("cursedKnown"), "saved cursedKnown");
    check(b.getBoolean("kept_lost"), "saved kept_lost");
    checkEq(b.getInt("custom_note_id"), 77, "saved custom_note_id");

    items::Item restored;
    restored.restoreFromBundle(b);
    checkEq(restored.quantity(), 3, "restored quantity");
    checkEq(restored.level(), 2, "restored level (via upgrade())");
    check(restored.levelKnown, "restored levelKnown");
    check(restored.cursed, "restored cursed");
    check(restored.cursedKnown, "restored cursedKnown");
    check(restored.keptThoughLostInvent, "restored kept_lost");
    checkEq(restored.customNoteID, 77, "restored custom_note_id");

    // A negative level restores through degrade().
    spd::Bundle neg;
    items::Item negative;
    negative.level(3);
    negative.storeInBundle(neg);
    // Overwrite the level key through a fresh bundle: store() wrote 3.
    spd::Bundle neg2;
    neg2.putInt("quantity", 1);
    neg2.putInt("level", -2);
    neg2.putBool("levelKnown", false);
    neg2.putBool("cursed", false);
    neg2.putBool("cursedKnown", false);
    neg2.putBool("kept_lost", false);
    items::Item negative2;
    negative2.restoreFromBundle(neg2);
    checkEq(negative2.level(), -2, "negative level restores via degrade()");

    // Missing keys are Java's opt* defaults: quantity 0, flags false, and
    // custom_note_id is only touched when present.
    spd::Bundle empty;
    items::Item fromEmpty;
    fromEmpty.customNoteID = 5;
    fromEmpty.restoreFromBundle(empty);
    checkEq(fromEmpty.quantity(), 0, "missing quantity is 0");
    checkEq(fromEmpty.level(), 0, "missing level leaves 0");
    check(!fromEmpty.levelKnown, "missing levelKnown false");
    check(!fromEmpty.cursed, "missing cursed false");
    check(!fromEmpty.cursedKnown, "missing cursedKnown false");
    check(!fromEmpty.keptThoughLostInvent, "missing kept_lost false");
    checkEq(fromEmpty.customNoteID, 5, "missing custom_note_id is untouched");

    // The quickslotpos key of a Java save is accepted, never fatal: outside a
    // Belongings restore it is not consumed (there is no Dungeon.quickslot to
    // place into) and the hint is dropped with the item, so the graph stays
    // loadable.
    spd::Bundle javaSave;
    javaSave.putInt("quantity", 1);
    javaSave.putInt("level", 0);
    javaSave.putBool("levelKnown", true);
    javaSave.putBool("cursed", false);
    javaSave.putBool("cursedKnown", true);
    javaSave.putInt("quickslotpos", 4);
    javaSave.putBool("kept_lost", false);
    items::Item fromJava;
    fromJava.restoreFromBundle(javaSave);
    checkEq(fromJava.quantity(), 1, "java save quantity");
    check(fromJava.isIdentified(), "java save flags");
}

void testRegistryIdentity() {
    items::Item item;
    checkStr(spd::String(item.javaClassName()),
             "com.shatteredpixel.shatteredpixeldungeon.items.Item",
             "Item save name");
    check(item.isInstanceOf(
              "com.shatteredpixel.shatteredpixeldungeon.items.Item"),
          "Item isInstanceOf itself");
    check(!item.isInstanceOf(
              "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
              "Dagger"),
          "Item is not a Dagger");
}

}  // namespace

int main() {
    testDefaults();
    testMessages();
    testLevels();
    testQuantityMergeSimilar();
    testTitleAndStatus();
    testBundle();
    testRegistryIdentity();

    if (g_failures == 0) {
        std::printf("test_item: all %d checks passed\n", g_checks);
        return 0;
    }
    std::fprintf(stderr, "test_item: %d of %d checks FAILED\n", g_failures,
                 g_checks);
    return 1;
}
