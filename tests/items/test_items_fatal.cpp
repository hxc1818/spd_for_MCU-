// Fatal-path tests for the item foundation's loud stubs.
//
// WHY A SUBPROCESS
//   spd::throwJavaException() logs and aborts the process; there is no
//   catching it. Each case re-executes this binary with the case name as
//   argv[1]; the child walks into the fatal call, and the parent only accepts
//   "the child died" as a pass. A child that survives returns the sentinel
//   42, so "the fatal call is missing" is distinguishable from "the child
//   crashed as expected". A case flagged mustAbort = false is the legal half
//   of an edge: the child must return 0 instead.
//
// WHAT IS FATAL ON PURPOSE (all documented in the owning headers)
//   * Heap::destroy() with no Dungeon.level (Java NPE).
//   * Heap::open() -- RingOfWealth is unported (always reached).
//   * Heap::Type.valueOf("BOGUS") -- Java's IllegalArgumentException.
//   * Heap::drop() with lost darts -- the TippedDart seam says > 0.
//   * Heap::explode() of the last item -- destroy() needs a level.
//   * Heap::title() of a FOR_SALE heap -- Shopkeeper::sellPrice.
//   * Heap::restoreFromBundle() of an empty bundle -- Type.valueOf("").
//   * Item::execute(DROP/THROW) with a null hero -- Java's NPE at
//     Hero::belongings (the port raises the same exception explicitly).
//     Any other action with a null hero falls through without touching the
//     hero, exactly like Java, so that case must NOT abort.
//   * Item::collect() -- Dungeon.hero/Bag.
//   * Item::onThrow() with no level -- Dungeon.level is null.
//   * Dagger::sneakAbility -- Hero and the scene/effects.
//   * Weapon::speedMultiplier -- RingOfFuror.
//   * ClothArmor::doEquip -- Hero and the equipment UI.
//   * Plant::Seed::couch() of a base seed -- plantClassName is null.
//   * Bundle::get() of a member whose __className uses the dotted source
//     spelling of a nested class -- the registry only knows '$'.
//   * Plant::trigger() with no level -- Dungeon.level is null.

#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClothArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Dagger.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Plant.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Sungrass.h"

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <unistd.h>
#endif

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace items = spdn::items;
namespace plants = spdn::plants;

// -- the cases: each one MUST abort ------------------------------------------

int32_t threeLostDarts() {
    return 3;
}

void caseHeapDestroyNoLevel() {
    items::Heap heap;
    heap.destroy();  // needs Dungeon.level
}

void caseHeapOpen() {
    items::Heap heap;
    heap.open(nullptr);  // reaches RingOfWealth
}

void caseHeapTypeValueOf() {
    items::Heap::typeValueOf("BOGUS");  // IllegalArgumentException
}

void caseHeapDropLostDarts() {
    items::Heap::setLostDartsProvider(&threeLostDarts);
    items::Heap heap;
    heap.drop(spd::makeRef<items::Item>());  // TippedDart/Dart stub
}

void caseHeapExplodeToDestroy() {
    items::Heap heap;
    heap.drop(spd::makeRef<plants::Sungrass::Seed>());
    heap.explode();  // last item removed -> destroy() -> no level
}

void caseHeapTitleForSale() {
    items::Heap heap;
    heap.type = items::Heap::Type::FOR_SALE;
    heap.drop(spd::makeRef<items::weapon::melee::Dagger>());
    heap.title();  // Shopkeeper::sellPrice
}

void caseHeapRestoreEmpty() {
    items::Heap heap;
    spd::Bundle empty;
    heap.restoreFromBundle(empty);  // Type.valueOf("")
}

void caseItemExecuteDrop() {
    const spd::Ref<items::Item> item = spd::makeRef<items::Item>();
    item->execute(nullptr, items::Item::AC_DROP);  // Hero::belongings
}

void caseItemExecuteThrow() {
    const spd::Ref<items::Item> item = spd::makeRef<items::Item>();
    item->execute(nullptr, items::Item::AC_THROW);  // Hero::belongings
}

// The legal half of the same edge: Java only dereferences the hero inside the
// DROP/THROW branches, so an unrelated action with a null hero is a no-op.
void caseItemExecuteOtherAction() {
    const spd::Ref<items::Item> item = spd::makeRef<items::Item>();
    item->execute(nullptr, "ZAP");
}

void caseItemCollect() {
    const spd::Ref<items::Item> item = spd::makeRef<items::Item>();
    item->collect();  // Dungeon.hero/Bag
}

void caseItemOnThrowNoLevel() {
    const spd::Ref<items::Item> item = spd::makeRef<items::Item>();
    item->onThrow(0);  // Dungeon.level is null
}

void caseDaggerSneak() {
    items::weapon::melee::Dagger dagger;
    items::weapon::melee::Dagger::sneakAbility(nullptr, 0, 5, 2, dagger);
}

void caseWeaponSpeed() {
    items::weapon::melee::Dagger dagger;
    dagger.speedMultiplier(nullptr);  // RingOfFuror
}

void caseArmorDoEquip() {
    items::armor::ClothArmor armor;
    armor.doEquip(nullptr);
}

void caseSeedCouchNoPlant() {
    plants::Plant::Seed seed;
    seed.couch(0, nullptr);  // plantClassName is null
}

void caseNestedDottedName() {
    // The JVM binary name ('$') is the only class identity. A save carrying
    // the dotted source spelling must fail loudly, not resolve by accident.
    spd::Bundle member;
    member.putString("__className",
                     "com.shatteredpixel.shatteredpixeldungeon.plants."
                     "Sungrass.Seed");
    spd::Bundle parent;
    parent.putBundle("it", member);
    parent.get("it");  // ClassNotFoundException
}

void casePlantTriggerNoLevel() {
    plants::Sungrass plant;
    plant.trigger();  // Dungeon.level is null
}

struct Case {
    const char* name;
    void (*fn)();
    // true: the child must die inside fn(). false: fn() must return normally
    // (a legal edge the same entry point reaches without an abort).
    bool mustAbort;
};

const Case kCases[] = {
    {"heap-destroy-no-level", caseHeapDestroyNoLevel, true},
    {"heap-open", caseHeapOpen, true},
    {"heap-type-valueof", caseHeapTypeValueOf, true},
    {"heap-drop-lost-darts", caseHeapDropLostDarts, true},
    {"heap-explode-to-destroy", caseHeapExplodeToDestroy, true},
    {"heap-title-for-sale", caseHeapTitleForSale, true},
    {"heap-restore-empty", caseHeapRestoreEmpty, true},
    {"item-execute-drop", caseItemExecuteDrop, true},
    {"item-execute-throw", caseItemExecuteThrow, true},
    {"item-execute-other-action", caseItemExecuteOtherAction, false},
    {"item-collect", caseItemCollect, true},
    {"item-onthrow-no-level", caseItemOnThrowNoLevel, true},
    {"dagger-sneak", caseDaggerSneak, true},
    {"weapon-speed", caseWeaponSpeed, true},
    {"armor-do-equip", caseArmorDoEquip, true},
    {"seed-couch-no-plant", caseSeedCouchNoPlant, true},
    {"nested-dotted-name", caseNestedDottedName, true},
    {"plant-trigger-no-level", casePlantTriggerNoLevel, true},
};

// -- re-exec plumbing --------------------------------------------------------

std::string selfExePath() {
#if defined(_WIN32)
    char buf[MAX_PATH];
    DWORD n = GetModuleFileNameA(nullptr, buf, MAX_PATH);
    if (n == 0 || n >= MAX_PATH) return std::string();
    return std::string(buf, n);
#else
    char buf[4096];
    ssize_t n = readlink("/proc/self/exe", buf, sizeof(buf) - 1);
    if (n <= 0) return std::string();
    buf[n] = '\0';
    return std::string(buf, static_cast<size_t>(n));
#endif
}

const int kSurvived = 42;  // child walked into the case and lived: a BUG
const int kBadCase = 43;   // parent handed the child an unknown case

int runChild(const char* name) {
    for (const Case& c : kCases) {
        if (std::string(c.name) == name) {
            std::fprintf(stderr, "fatal-case %s: entering\n", name);
            c.fn();
            if (c.mustAbort) {
                // Reaching this means the "fatal" call was not fatal.
                std::fprintf(stderr,
                             "fatal-case %s: SURVIVED, expected abort\n", name);
                return kSurvived;
            }
            std::fprintf(stderr, "fatal-case %s: returned as expected\n", name);
            return 0;
        }
    }
    std::fprintf(stderr, "fatal-case: no such case '%s'\n", name);
    return kBadCase;
}

int runParent(const std::string& exe) {
    int failures = 0;
    for (const Case& c : kCases) {
        // Quote the exe path: the build dir may contain spaces.
        std::string cmd = "\"" + exe + "\" " + c.name;
        int rc = std::system(cmd.c_str());
        bool died = rc != 0 && rc != kSurvived && rc != kBadCase;
        bool ok = c.mustAbort ? died : rc == 0;
        std::printf("  %-24s -> child exit %d (%s)\n", c.name, rc,
                    ok ? (c.mustAbort ? "aborted as expected"
                                     : "returned as expected")
                       : (c.mustAbort ? "DID NOT ABORT" : "UNEXPECTED ABORT"));
        if (!ok) ++failures;
    }
    return failures == 0 ? 0 : 1;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc > 1) return runChild(argv[1]);

    std::string exe = selfExePath();
    if (exe.empty()) {
        std::fprintf(stderr, "FAIL: cannot locate this binary for re-exec\n");
        return 1;
    }
    return runParent(exe);
}
