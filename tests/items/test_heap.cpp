// Unit tests for com.shatteredpixel.shatteredpixeldungeon.items.Heap.
//
// WHAT THIS PINS:
//  1. Type.valueOf(): every constant, and the IllegalArgumentException
//     behaviour on an unknown name (fatal, covered by test_items_fatal).
//  2. The LinkedList semantics Java relies on: addFirst ordering, addLast for
//     dropsDownHeap, stacking merges on drop, remove, replace (merge into an
//     existing similar item instead of inserting), peek/pickUp.
//  3. The save format key by key in Java's insertion order, the Type name
//     spelling, and a full round-trip through the class registry.
//  4. burn()/freeze()/explode() with only ported items: Java leaves
//     equipment alone, so a heap with a dagger survives a burn/freeze, and
//     explode() discards the non-equipment seed while keeping the dagger.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Dagger.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Sungrass.h"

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

void checkStr(const std::string& got, const char* want, const char* what) {
    ++g_checks;
    if (got != want) {
        std::fprintf(stderr, "FAIL: %s (got \"%s\", want \"%s\")\n", what,
                     got.c_str(), want);
        ++g_failures;
    }
}

spd::Ref<items::Item> plainItem(int quantity) {
    spd::Ref<items::Item> i = spd::makeRef<items::Item>();
    i->quantity(quantity);
    return i;
}

void testTypeValueOf() {
    using Type = items::Heap::Type;
    const Type want[] = {Type::HEAP,          Type::FOR_SALE,
                         Type::CHEST,         Type::LOCKED_CHEST,
                         Type::CRYSTAL_CHEST, Type::TOMB,
                         Type::SKELETON,      Type::REMAINS};
    for (int i = 0; i < 8; ++i) {
        check(items::Heap::typeValueOf(items::Heap::typeNames()[i]) == want[i],
              "typeValueOf matches declaration order");
    }
    checkStr(items::Heap::typeNames()[0], "HEAP", "first type name");
    checkStr(items::Heap::typeNames()[7], "REMAINS", "last type name");
}

void testDropOrderAndStacking() {
    items::Heap heap;

    const spd::Ref<items::weapon::melee::Dagger> a =
        spd::makeRef<items::weapon::melee::Dagger>();
    const spd::Ref<items::weapon::melee::Dagger> b =
        spd::makeRef<items::weapon::melee::Dagger>();
    heap.drop(a);
    heap.drop(b);
    // Non-stackable drops go to the front: the last dropped is first.
    checkEq(heap.size(), 2, "two daggers in heap");
    check(heap.items.get(0) == b, "last dropped is first");
    check(heap.items.get(1) == a, "first dropped is last");
    check(heap.peek() == b, "peek returns the first item");

    // A dropsDownHeap item goes to the back.
    const spd::Ref<items::Item> low = plainItem(1);
    low->dropsDownHeap = true;
    heap.drop(low);
    check(heap.items.get(heap.size() - 1) == low,
          "dropsDownHeap item goes to the back");

    // Stackable similar items merge into the existing one.
    items::Heap stack;
    const spd::Ref<items::Item> s1 = plainItem(2);
    s1->stackable = true;
    const spd::Ref<items::Item> s2 = plainItem(3);
    s2->stackable = true;
    stack.drop(s1);
    stack.drop(s2);
    checkEq(stack.size(), 1, "stackable drop merges to one entry");
    checkEq(stack.peek()->quantity(), 5, "merged quantity");
    checkEq(s2->quantity(), 0, "merged-away item is zeroed");
}

void testPickUpRemoveReplace() {
    items::Heap heap;
    const spd::Ref<items::Item> a = plainItem(1);
    const spd::Ref<items::Item> b = plainItem(1);
    heap.drop(a);
    heap.drop(b);  // [b, a]

    check(heap.pickUp() == b, "pickUp removes and returns the first");
    checkEq(heap.size(), 1, "pickUp leaves the rest");
    check(heap.peek() == a, "peek after pickUp");

    const spd::Ref<items::Item> c = plainItem(1);
    heap.drop(c);  // [c, a]
    heap.remove(c);
    checkEq(heap.size(), 1, "remove drops one item");
    check(heap.peek() == a, "remove keeps the other");

    // replace with a similar item merges into the existing entry.
    const spd::Ref<items::Item> d = plainItem(2);
    const spd::Ref<items::Item> e = plainItem(3);
    const spd::Ref<items::Item> e2 = plainItem(4);
    items::Heap mergeHeap;
    mergeHeap.drop(d);   // [d]
    mergeHeap.drop(e);   // non-stackable: [e, d]
    mergeHeap.replace(e, e2);  // e removed; d is similar to e2 -> d.merge(e2)
    checkEq(mergeHeap.size(), 1, "replace merges into a similar item");
    checkEq(mergeHeap.peek()->quantity(), 6, "replace merge quantity 2+4");
    checkEq(e2->quantity(), 0, "replace merge zeroes the replacement");

    // replace with a non-similar item inserts at the old index.
    const spd::Ref<items::Item> f = plainItem(1);
    items::Heap insertHeap;
    insertHeap.drop(f);  // [f]
    const spd::Ref<items::Item> g = plainItem(9);
    insertHeap.replace(f, g);
    checkEq(insertHeap.size(), 1, "replace keeps size");
    check(insertHeap.peek() == g, "replace inserts the new item");
    checkEq(insertHeap.peek()->quantity(), 9, "replace keeps the new item");
}

void testHaunted() {
    items::Heap heap;
    const spd::Ref<items::Item> item = plainItem(1);
    item->cursed = true;
    heap.drop(item);
    heap.setHauntedIfCursed();
    check(heap.haunted, "cursed heap is haunted");
    check(item->cursedKnown, "setHauntedIfCursed reveals the curse");

    items::Heap clean;
    clean.drop(plainItem(1));
    clean.setHauntedIfCursed();
    check(!clean.haunted, "uncursed heap is not haunted");
}

void testBurnFreezeExplode() {
    // Equipment is untouched by burn()/freeze().
    items::Heap heap;
    heap.drop(spd::makeRef<items::weapon::melee::Dagger>());
    heap.drop(spd::makeRef<spdn::plants::Sungrass::Seed>());
    heap.burn();
    checkEq(heap.size(), 2, "burn leaves equipment/seed alone");
    heap.freeze();
    checkEq(heap.size(), 2, "freeze leaves equipment/seed alone");

    // explode(): equipment survives (isUpgradable), the seed is discarded.
    items::Heap boom;
    boom.drop(spd::makeRef<items::weapon::melee::Dagger>());
    boom.drop(spd::makeRef<spdn::plants::Sungrass::Seed>());
    checkEq(boom.size(), 2, "explode setup");
    boom.explode();
    checkEq(boom.size(), 1, "explode discards the seed");
    checkStr(boom.peek()->javaClassName(),
             "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
             "Dagger",
             "explode keeps the dagger");
}

void testTitles() {
    items::Heap heap;
    heap.type = items::Heap::Type::CHEST;
    checkStr(heap.title().str(), "Chest", "chest title");
    checkStr(heap.info().str(), "You won't know what's inside until you open it!",
             "chest info");

    heap.type = items::Heap::Type::LOCKED_CHEST;
    checkStr(heap.title().str(), "Locked chest", "locked chest title");
    heap.type = items::Heap::Type::CRYSTAL_CHEST;
    checkStr(heap.title().str(), "Crystal chest", "crystal chest title");
    heap.type = items::Heap::Type::TOMB;
    checkStr(heap.title().str(), "Tomb", "tomb title");
    heap.type = items::Heap::Type::SKELETON;
    checkStr(heap.title().str(), "Skeletal remains", "skeleton title");
    heap.type = items::Heap::Type::REMAINS;
    checkStr(heap.title().str(), "Hero's remains", "remains title");

    // Default heap: the top item's title/info.
    items::Heap itemHeap;
    itemHeap.drop(spd::makeRef<items::weapon::melee::Dagger>());
    checkStr(itemHeap.title().str(), "dagger", "heap title from item");
    // Item.info() is desc() plus the weapon stats block for a dagger.
    const std::string info = itemHeap.info().str();
    check(info.rfind("A simple iron dagger with a worn wooden handle.", 0) ==
              0,
          "heap info starts with the item desc");
    check(info.find("tier-1") != std::string::npos,
          "heap info carries the weapon stats");
}

void testBundle() {
    items::Heap heap;
    heap.pos = 42;
    heap.seen = true;
    heap.type = items::Heap::Type::CHEST;
    heap.drop(spd::makeRef<items::weapon::melee::Dagger>());
    const spd::Ref<spdn::plants::Sungrass::Seed> seed =
        spd::makeRef<spdn::plants::Sungrass::Seed>();
    seed->quantity(2);
    heap.drop(seed);
    // drop() clears hidden (Java: hidden = false at the top of every drop),
    // so set the flags after filling the heap.
    heap.haunted = true;
    heap.autoExplored = true;
    heap.hidden = true;

    spd::Bundle b;
    heap.storeInBundle(b);

    const std::vector<std::string> keys = b.getKeys();
    const std::vector<std::string> want = {
        "pos", "seen", "type", "items", "haunted", "auto_explored", "hidden"};
    check(keys == want, "Heap save keys and order");

    checkEq(b.getInt("pos"), 42, "saved pos");
    check(b.getBoolean("seen"), "saved seen");
    checkStr(b.getString("type"), "CHEST", "saved type is the enum name");
    check(b.getBoolean("haunted"), "saved haunted");
    check(b.getBoolean("auto_explored"), "saved auto_explored");
    check(b.getBoolean("hidden"), "saved hidden");

    const std::vector<spd::Bundle> rawItems = b.getBundleArray("items");
    checkEq(static_cast<long long>(rawItems.size()), 2, "saved item count");
    checkStr(rawItems[0].getString("__className"),
             "com.shatteredpixel.shatteredpixeldungeon.plants.Sungrass$Seed",
             "first saved item is the seed (last dropped)");
    checkStr(rawItems[1].getString("__className"),
             "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
             "Dagger",
             "second saved item is the dagger");

    items::Heap restored;
    restored.restoreFromBundle(b);
    checkEq(restored.pos, 42, "restored pos");
    check(restored.seen, "restored seen");
    check(restored.type == items::Heap::Type::CHEST, "restored type");
    check(restored.haunted, "restored haunted");
    check(restored.autoExplored, "restored autoExplored");
    check(restored.hidden, "restored hidden");
    checkEq(restored.size(), 2, "restored item count");
    checkStr(restored.items.get(0)->javaClassName(),
             "com.shatteredpixel.shatteredpixeldungeon.plants.Sungrass$Seed",
             "restored first item class");
    checkEq(restored.items.get(0)->quantity(), 2, "restored seed quantity");
    checkStr(restored.items.get(1)->javaClassName(),
             "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
             "Dagger",
             "restored second item class");

    // A second heap in the same bundle: Heap writes no class key of its own
    // (putCollection adds __className per element); the round-trip above
    // proves the registry path.
    check(spd::findClass(
              "com.shatteredpixel.shatteredpixeldungeon.items.Heap") !=
              nullptr,
          "Heap is registered");
}

}  // namespace

int main() {
    testTypeValueOf();
    testDropOrderAndStacking();
    testPickUpRemoveReplace();
    testHaunted();
    testBurnFreezeExplode();
    testTitles();
    testBundle();

    if (g_failures == 0) {
        std::printf("test_heap: all %d checks passed\n", g_checks);
        return 0;
    }
    std::fprintf(stderr, "test_heap: %d of %d checks FAILED\n", g_failures,
                 g_checks);
    return 1;
}
