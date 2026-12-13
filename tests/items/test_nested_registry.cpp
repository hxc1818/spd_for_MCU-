// Registry-naming round-trip for a NESTED Bundlable class.
//
// Java has one class name: Class.getName(), the JVM BINARY name, which joins
// nested classes with '$' (e.g. ...plants.Sungrass$Seed). That is exactly the
// string a save file stores as __className, so the C++ registry must be keyed
// by it and javaClassName() must return it. Dotted source spellings
// (...Sungrass.Seed) are NOT identities.
//
// WHAT THIS PINS:
//  1. findClass() resolves the '$' spelling and rejects the dotted one.
//  2. javaClassName()/isInstanceOf()/MessageClass all agree on '$' -- the
//     same string the Messages properties keys use (plants.sungrass$seed.*).
//  3. A Heap store/restore round-trip preserves a nested-class item: the
//     written __className is the '$' spelling and the restored object is the
//     same C++ class.
//  4. Bundle.get() restores a hand-built member whose __className is '$'.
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
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Sungrass.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace items = spdn::items;
namespace plants = spdn::plants;

const char* const kSungrassSeed =
    "com.shatteredpixel.shatteredpixeldungeon.plants.Sungrass$Seed";
const char* const kPlantSeed =
    "com.shatteredpixel.shatteredpixeldungeon.plants.Plant$Seed";
const char* const kSungrassSeedDotted =
    "com.shatteredpixel.shatteredpixeldungeon.plants.Sungrass.Seed";

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const char* what) {
    ++g_checks;
    if (!ok) {
        std::fprintf(stderr, "FAIL: %s\n", what);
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

void testRegistryKeys() {
    check(spd::findClass(kSungrassSeed) != nullptr,
          "registry resolves Sungrass$Seed");
    check(spd::findClass(kPlantSeed) != nullptr,
          "registry resolves Plant$Seed");
    check(spd::findClass(kSungrassSeedDotted) == nullptr,
          "registry rejects the dotted spelling");
}

void testIdentityAndMessages() {
    plants::Sungrass::Seed seed;
    checkStr(seed.javaClassName(), kSungrassSeed, "seed javaClassName is '$'");
    check(seed.isInstanceOf(kSungrassSeed), "seed isInstanceOf itself");
    check(seed.isInstanceOf(kPlantSeed), "seed isInstanceOf Plant$Seed");
    check(!seed.isInstanceOf(kSungrassSeedDotted),
          "seed is not the dotted name");
    checkStr(seed.messageClass()->name, kSungrassSeed,
             "MessageClass name equals javaClassName for a nested class");
    // Same '$' string, so the baked properties key resolves.
    checkStr(seed.name().str(), "seed of sungrass", "seed Messages lookup");
}

void testRegistryConstruction() {
    spd::Bundlable* const raw = spd::newInstance(kSungrassSeed);
    check(raw != nullptr, "newInstance(Sungrass$Seed)");
    if (raw == nullptr) return;
    const spd::Ref<items::Item> item(static_cast<items::Item*>(raw));
    checkStr(item->javaClassName(), kSungrassSeed, "constructed class name");
    check(item->isInstanceOf(kPlantSeed), "constructed seed is a Plant$Seed");
    item->quantity(3);
    check(item->value() == 30, "constructed seed value");
}

void testHeapRoundTrip() {
    items::Heap heap;
    const spd::Ref<plants::Sungrass::Seed> seed =
        spd::makeRef<plants::Sungrass::Seed>();
    seed->quantity(2);
    heap.drop(seed);

    spd::Bundle b;
    heap.storeInBundle(b);

    const std::vector<spd::Bundle> saved = b.getBundleArray("items");
    check(saved.size() == 1, "one saved item");
    checkStr(saved[0].getString("__className"), kSungrassSeed,
             "saved __className is the '$' spelling");

    items::Heap restored;
    restored.restoreFromBundle(b);
    check(restored.size() == 1, "restored one item");
    if (restored.size() != 1) return;
    checkStr(restored.peek()->javaClassName(), kSungrassSeed,
             "restored class name");
    check(restored.peek()->isInstanceOf(kPlantSeed),
          "restored item is a Plant$Seed");
    check(restored.peek()->quantity() == 2, "restored quantity");
}

void testBundleGetNested() {
    spd::Bundle member;
    member.putString("__className", kSungrassSeed);
    member.putInt("quantity", 4);
    member.putInt("level", 0);
    member.putBool("levelKnown", true);
    member.putBool("cursed", false);
    member.putBool("cursedKnown", true);
    member.putBool("kept_lost", false);

    spd::Bundle parent;
    parent.putBundle("it", member);

    spd::Bundlable* const raw = parent.get("it");
    check(raw != nullptr, "Bundle.get restores a nested-class member");
    if (raw == nullptr) return;
    const spd::Ref<items::Item> item(static_cast<items::Item*>(raw));
    checkStr(item->javaClassName(), kSungrassSeed, "Bundle.get class name");
    check(item->quantity() == 4, "Bundle.get quantity");
}

}  // namespace

int main() {
    testRegistryKeys();
    testIdentityAndMessages();
    testRegistryConstruction();
    testHeapRoundTrip();
    testBundleGetNested();

    if (g_failures == 0) {
        std::printf("test_nested_registry: all %d checks passed\n", g_checks);
        return 0;
    }
    std::fprintf(stderr, "test_nested_registry: %d of %d checks FAILED\n",
                 g_failures, g_checks);
    return 1;
}
