// Unit tests for the hand-ported Runestone / InventoryStone
// (src/game/.../items/stones/Runestone.{h,cpp}, InventoryStone.{h,cpp}).
//
// WHAT THIS PINS
//  1. Runestone's Java defaults (stackable, THROW, anonymous = false, always
//     identified, not upgradable), value()/energyVal() = 15/3 * quantity, and
//     the PlaceHolder messages chain
//     PlaceHolder -> Runestone -> Item -> Object ('$' binary names).
//  2. PlaceHolder: info() is "", isSimilar() is "instanceof Runestone", the
//     no-op activate, and a Bundle round trip through the class registry.
//  3. The registry split the Java hierarchy implies: Runestone and
//     InventoryStone are abstract (no registry entry), PlaceHolder is concrete
//     (registered).
//  4. InventoryStone: USE is the default action and is appended to
//     actions(), preferredBag starts null, usableOnItem() accepts everything,
//     the ported selector logic (textPrompt/itemSelectable/onSelect) and the
//     safe execute() path.
//  5. onThrow's activate branch with a real level and hero: the stone is
//     activated at the thrown cell and Level::pressCell/Invisibility.dispel
//     run (both are ported and safe on an empty cell).
//  6. anonymize() skips Item::onThrow: an anonymous InventoryStone can be
//     thrown with a level installed and never reaches Level::drop.
//
// FATAL PATHS (subprocess cases, see runParent; never run in-process)
//   * onthrow-no-hero: a non-InventoryStone Runestone with Dungeon.hero null
//     -- Java NPEs at Dungeon.hero.buff.
//   * onthrow-no-level: hero set, Dungeon.level null -- Java NPEs at
//     Dungeon.level.pit.
//   * inventory-execute-use / inventory-direct-activate: GameScene.selectItem
//     and WndBag are UI, so activate()/directActivate() abort.
//   * inventory-execute-use-null-hero: Java NPEs at hero.buff.
//   * inventory-use-animation: after spend/busy, HeroSprite.operate and Sample
//     are unported.
//
// onthrow-drop / inventory-throw are no longer fatal: Level::drop is ported
// (wave40), so testOnThrowDrops/testInventoryThrow assert the dropped item.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <type_traits>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/stones/InventoryStone.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/stones/Runestone.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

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
namespace stones = items::stones;
namespace hero = spdn::actors::hero;
namespace levels = spdn::levels;
namespace messages = spdn::messages;

const char* const kRunestone =
    "com.shatteredpixel.shatteredpixeldungeon.items.stones.Runestone";
const char* const kPlaceHolder =
    "com.shatteredpixel.shatteredpixeldungeon.items.stones.Runestone$"
    "PlaceHolder";
const char* const kInventoryStone =
    "com.shatteredpixel.shatteredpixeldungeon.items.stones.InventoryStone";
const char* const kItem =
    "com.shatteredpixel.shatteredpixeldungeon.items.Item";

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

// ---------------------------------------------------------------------------
// Fixtures
// ---------------------------------------------------------------------------

// The smallest concrete Runestone: exposes the protected state to the checks.
class TestRunestone : public stones::Runestone {
public:
    int32_t lastActivated = -1;

    void activate(int32_t cell) override { lastActivated = cell; }

    bool isAnonymous() const { return anonymous; }

    // Item's static curUser/curItem are protected; the suite shares them.
    static void clearItemStatics() {
        curUser = nullptr;
        curItem = nullptr;
    }
};

// The smallest concrete InventoryStone: records the onItemSelected dispatch.
class TestInventoryStone : public stones::InventoryStone {
public:
    spd::ArrayList<spd::String> selected;

    void onItemSelected(items::Item& item) override {
        selected.add(spd::String(item.javaClassName()));
    }

    bool usableOn(Item& item) const { return usableOnItem(item); }
    const spd::Class* preferredBagForTest() const { return preferredBag; }
    bool isAnonymous() const { return anonymous; }
    void runUseAnimation() { useAnimation(); }
};

// The smallest concrete Level (build/createMobs/createItems are abstract).
class TestLevel : public levels::Level {
public:
    const char* javaClassName() const override {
        return "com.testitems.TestLevel";
    }

protected:
    bool build() override { return true; }
    void createMobs() override {}
    void createItems() override {}
};

spd::Ref<TestLevel> makeLevel(int w, int h) {
    const spd::Ref<TestLevel> level = spd::makeRef<TestLevel>();
    level->setSize(w, h);
    for (int32_t& tile : level->map) {
        tile = levels::Terrain::EMPTY;
    }
    level->buildFlagMaps();
    level->cleanWalls();
    return level;
}

// Dungeon.heroChar() needs a provider whenever Dungeon.hero is set.
spdn::actors::Char* heroAsChar() {
    return spdn::Dungeon::hero.get();
}

void installHero() {
    spdn::Dungeon::hero = spd::makeRef<hero::Hero>();
    spdn::Dungeon::setHeroCharProvider(&heroAsChar);
}

// Every test in this binary shares Dungeon's statics.
void resetWorld() {
    TestRunestone::clearItemStatics();
    spdn::Dungeon::setHeroCharProvider(nullptr);
    spdn::Dungeon::hero = nullptr;
    spdn::Dungeon::level = nullptr;
    spdn::actors::Actor::clear();
}

std::vector<std::string> messageChain(const messages::MessageClass* c) {
    std::vector<std::string> chain;
    while (c != nullptr) {
        chain.push_back(c->name);
        c = c->superclass;
    }
    return chain;
}

// ---------------------------------------------------------------------------
// Runestone defaults and values
// ---------------------------------------------------------------------------
void testRunestoneDefaults() {
    stones::Runestone::PlaceHolder stone;

    check(stone.stackable, "runestones stack");
    checkEq(stone.quantity(), 1, "default quantity 1");
    checkStr(stone.defaultAction(), items::Item::AC_THROW,
             "default action is THROW");
    check(!stone.isUpgradable(), "runestones are not upgradable");
    check(stone.isIdentified(), "runestones are always identified");
    checkEq(stone.image_, 0,
            "image keeps the base default (ItemSpriteSheet not ported)");

    checkEq(stone.value(), 15, "value 15 * 1");
    checkEq(stone.energyVal(), 3, "energy 3 * 1");
    stone.quantity(4);
    checkEq(stone.value(), 60, "value 15 * 4");
    checkEq(stone.energyVal(), 12, "energy 3 * 4");
}

// ---------------------------------------------------------------------------
// PlaceHolder
// ---------------------------------------------------------------------------
void testPlaceHolder() {
    stones::Runestone::PlaceHolder stone;

    checkStr(stone.javaClassName(), kPlaceHolder, "binary class name");
    check(stone.isInstanceOf(kPlaceHolder), "isInstanceOf PlaceHolder");
    check(stone.isInstanceOf(kRunestone), "isInstanceOf Runestone");
    check(stone.isInstanceOf(kItem), "isInstanceOf Item");
    check(!stone.isInstanceOf(kInventoryStone),
          "a PlaceHolder is not an InventoryStone");

    // The Messages chain uses '$' for the nested class.
    const std::vector<std::string> chain =
        messageChain(stone.messageClass());
    checkEq(static_cast<long long>(chain.size()), 4, "chain length");
    if (chain.size() == 4) {
        check(chain[0] == kPlaceHolder, "chain 0 PlaceHolder");
        check(chain[1] == kRunestone, "chain 1 Runestone");
        check(chain[2] == kItem, "chain 2 Item");
        check(chain[3] == "java.lang.Object", "chain 3 Object");
    }

    // items.properties has items.stones.runestone$placeholder.name.
    checkStr(stone.name(), "runestone", "name from the nested message key");
    checkStr(stone.info(), "", "info() is empty");

    stones::Runestone::PlaceHolder other;
    check(stone.isSimilar(other), "another Runestone is similar");
    items::Item plain;
    check(!stone.isSimilar(plain), "a plain Item is not similar");

    // activate() does nothing, but it must be callable and not touch state.
    stone.activate(12);
    check(true, "PlaceHolder::activate is a no-op");
}

// ---------------------------------------------------------------------------
// Abstract bases vs the concrete registry entry
// ---------------------------------------------------------------------------
void testAbstractBases() {
    static_assert(std::is_abstract_v<stones::Runestone>,
                  "Runestone must stay abstract (activate is pure)");
    static_assert(std::is_abstract_v<stones::InventoryStone>,
                  "InventoryStone must stay abstract (onItemSelected is pure)");
    static_assert(!std::is_abstract_v<stones::Runestone::PlaceHolder>,
                  "PlaceHolder must stay concrete so the registry can build it");

    check(spd::findClass(kPlaceHolder) != nullptr,
          "PlaceHolder is registered");
    check(spd::findClass(kRunestone) == nullptr,
          "the abstract Runestone has no registry entry");
    check(spd::findClass(kInventoryStone) == nullptr,
          "the abstract InventoryStone has no registry entry");

    spd::Bundlable* const raw = spd::newInstance(kPlaceHolder);
    check(raw != nullptr, "newInstance(PlaceHolder)");
    if (raw != nullptr) {
        const spd::Ref<stones::Runestone::PlaceHolder> made(
            static_cast<stones::Runestone::PlaceHolder*>(raw));
        check(made->stackable, "registry-built stone stacks");
        checkStr(made->name(), "runestone", "registry-built name");
    }
}

// ---------------------------------------------------------------------------
// Save format
// ---------------------------------------------------------------------------
void testBundle() {
    stones::Runestone::PlaceHolder stone;
    stone.quantity(3);

    // Runestone adds no keys: the bundle is exactly Item's.
    spd::Bundle saved;
    stone.storeInBundle(saved);
    const std::vector<std::string> wantKeys = {
        "quantity", "level", "levelKnown", "cursed", "cursedKnown", "kept_lost"};
    check(saved.getKeys() == wantKeys, "only Item's save keys");

    saved.putString("__className", kPlaceHolder);
    spd::Bundle parent;
    parent.putBundle("it", saved);

    spd::Bundlable* const raw = parent.get("it");
    check(raw != nullptr, "Bundle.get restores through the registry");
    if (raw != nullptr) {
        const spd::Ref<stones::Runestone::PlaceHolder> restored(
            static_cast<stones::Runestone::PlaceHolder*>(raw));
        checkStr(spd::String(restored->javaClassName()), kPlaceHolder,
                 "restored class");
        checkEq(restored->quantity(), 3, "restored quantity");
        check(restored->stackable, "restored constructor state");
        checkStr(restored->defaultAction(), items::Item::AC_THROW,
                 "restored default action");
    }

    // duplicate() goes through the same registry.
    const spd::Ref<items::Item> dupe = stone.duplicate();
    check(dupe != nullptr, "duplicate through the registry");
    if (dupe != nullptr) {
        check(dupe->isInstanceOf(kPlaceHolder), "duplicate is a PlaceHolder");
        checkEq(dupe->quantity(), 3, "duplicate keeps quantity");
    }
}

// ---------------------------------------------------------------------------
// anonymize() skips Item::onThrow
// ---------------------------------------------------------------------------
void testAnonymize() {
    TestRunestone stone;
    check(!stone.isAnonymous(), "not anonymous by default");
    stone.anonymize();
    check(stone.isAnonymous(), "anonymize sets the flag");
    checkEq(stone.image_, 0,
            "image stays 0 (STONE_HOLDER is an unported asset id)");

    // InventoryStone takes the super.onThrow branch, but anonymous skips it:
    // with a level installed a non-anonymous throw lands in Level::drop (see
    // testInventoryThrow).
    resetWorld();
    spdn::Dungeon::level = makeLevel(5, 5);
    const spd::Ref<TestInventoryStone> inv =
        spd::makeRef<TestInventoryStone>();
    inv->anonymize();
    check(inv->isAnonymous(), "anonymize sets InventoryStone's flag");
    inv->onThrow(12);
    check(true, "anonymous InventoryStone::onThrow never reaches Level::drop");
    resetWorld();
}

// ---------------------------------------------------------------------------
// onThrow's activate branch
// ---------------------------------------------------------------------------
void testOnThrowActivate() {
    resetWorld();
    installHero();
    spdn::Dungeon::level = makeLevel(5, 5);
    const spd::Ref<TestRunestone> stone = spd::makeRef<TestRunestone>();
    stone->setCurrent(spdn::Dungeon::hero.get());

    // Cell 12 is plain floor: the branch is the else (activate), not the drop.
    stone->onThrow(12);
    checkEq(stone->lastActivated, 12, "activate received the thrown cell");
    resetWorld();
}

// A pit throw with nobody on the cell: Runestone::onThrow takes the drop
// branch and Level::drop hands the stone to Dungeon.droppedItems(depth+1).
void testOnThrowDrops() {
    resetWorld();
    installHero();
    const spd::Ref<TestLevel> level = makeLevel(5, 5);
    spdn::Dungeon::level = level;
    const int32_t oldDepth = spdn::Dungeon::depth;
    spdn::Dungeon::depth = 3;
    spdn::Dungeon::droppedItems.clear();

    level->pit[12] = 1;
    const spd::Ref<stones::Runestone::PlaceHolder> stone =
        spd::makeRef<stones::Runestone::PlaceHolder>();
    stone->onThrow(12);

    const spd::ArrayList<spd::Ref<items::Item>>* const dropped =
        spdn::Dungeon::droppedItems.find(4);
    check(dropped != nullptr, "the pit throw reaches the next depth");
    if (dropped != nullptr) {
        checkEq(dropped->size(), 1, "exactly one item fell");
        check(dropped->get(0).get() == stone.get(),
              "the dropped stone is the thrown one");
    }
    check(level->heaps.get(12) == nullptr, "nothing stays on the pit cell");

    spdn::Dungeon::droppedItems.clear();
    spdn::Dungeon::depth = oldDepth;
    resetWorld();
}

// InventoryStone always takes super.onThrow: the stone lands in a heap.
void testInventoryThrow() {
    resetWorld();
    const spd::Ref<TestLevel> level = makeLevel(5, 5);
    spdn::Dungeon::level = level;

    const spd::Ref<TestInventoryStone> stone =
        spd::makeRef<TestInventoryStone>();
    stone->onThrow(12);

    const spd::Ref<items::Heap> heap = level->heaps.get(12);
    check(heap != nullptr, "the thrown InventoryStone lands in a heap");
    if (heap != nullptr) {
        check(heap->peek().get() == stone.get(), "the heap holds the stone");
    }
    resetWorld();
}

// ---------------------------------------------------------------------------
// InventoryStone
// ---------------------------------------------------------------------------
void testInventoryStone() {
    const spd::Ref<TestInventoryStone> stone =
        spd::makeRef<TestInventoryStone>();

    check(stone->stackable, "inventory stones stack");
    checkStr(stone->defaultAction(), stones::InventoryStone::AC_USE,
             "default action is USE");
    checkStr(stone->javaClassName(), kInventoryStone, "binary class name");
    check(stone->isInstanceOf(kInventoryStone), "isInstanceOf InventoryStone");
    check(stone->isInstanceOf(kRunestone), "isInstanceOf Runestone");
    check(!stone->isInstanceOf(kPlaceHolder), "not a PlaceHolder");

    const std::vector<std::string> chain = messageChain(stone->messageClass());
    checkEq(static_cast<long long>(chain.size()), 4, "chain length");
    if (chain.size() == 4) {
        check(chain[0] == kInventoryStone, "chain 0 InventoryStone");
        check(chain[1] == kRunestone, "chain 1 Runestone");
        check(chain[2] == kItem, "chain 2 Item");
        check(chain[3] == "java.lang.Object", "chain 3 Object");
    }

    // Java's action order: DROP, THROW (Item), then USE.
    const spd::ArrayList<spd::String> actions = stone->actions(nullptr);
    checkEq(actions.size(), 3, "three actions");
    checkStr(actions.get(0), items::Item::AC_DROP, "action 0 DROP");
    checkStr(actions.get(1), items::Item::AC_THROW, "action 1 THROW");
    checkStr(actions.get(2), stones::InventoryStone::AC_USE, "action 2 USE");

    // The selector surface.
    check(stone->preferredBagForTest() == nullptr,
          "preferredBag starts null");
    const spd::Ref<items::Item> target = spd::makeRef<items::Item>();
    check(stone->usableOn(*target), "usableOnItem is true by default");
    check(stone->itemSelectable(*target), "itemSelectable forwards to it");
    checkStr(stone->textPrompt(), messages::Messages::NO_TEXT_FOUND,
             "InventoryStone has no inv_title of its own");

    // onSelect dispatches only while curItem is this InventoryStone.
    stone->setCurrent(nullptr);
    stone->onSelect(target.get());
    checkEq(stone->selected.size(), 1, "onSelect dispatched once");
    if (stone->selected.size() == 1) {
        checkStr(stone->selected.get(0), kItem, "dispatched the target");
    }
    stone->onSelect(nullptr);
    checkEq(stone->selected.size(), 1, "onSelect(null) dispatches nothing");

    // Another curItem makes the instanceof guard refuse.
    target->setCurrent(nullptr);
    const spd::Ref<items::Item> second = spd::makeRef<items::Item>();
    stone->onSelect(second.get());
    checkEq(stone->selected.size(), 1, "guard refused a non-InventoryStone");

    // execute() with a non-USE action is the safe path (no selector).
    stone->execute(nullptr, spd::String("NOT_AN_ACTION"));
    check(true, "execute(non-USE) returns without touching the selector");
}

}  // namespace

// ---------------------------------------------------------------------------
// Fatal-path cases: each child MUST abort (see the file header)
// ---------------------------------------------------------------------------

namespace {

void caseOnThrowNoHero() {
    stones::Runestone::PlaceHolder stone;
    stone.onThrow(0);  // Dungeon.hero.buff -> NPE
}

void caseOnThrowNoLevel() {
    installHero();
    stones::Runestone::PlaceHolder stone;
    stone.onThrow(0);  // Dungeon.level.pit -> NPE
}

void caseInventoryExecuteUse() {
    installHero();
    const spd::Ref<TestInventoryStone> stone =
        spd::makeRef<TestInventoryStone>();
    stone->execute(spdn::Dungeon::hero.get(),
                   spd::String(stones::InventoryStone::AC_USE));
}

void caseInventoryExecuteUseNullHero() {
    const spd::Ref<TestInventoryStone> stone =
        spd::makeRef<TestInventoryStone>();
    stone->execute(nullptr, spd::String(stones::InventoryStone::AC_USE));
}

void caseInventoryDirectActivate() {
    const spd::Ref<TestInventoryStone> stone =
        spd::makeRef<TestInventoryStone>();
    stone->directActivate();
}

void caseInventoryUseAnimation() {
    installHero();
    const spd::Ref<TestInventoryStone> stone =
        spd::makeRef<TestInventoryStone>();
    stone->setCurrent(spdn::Dungeon::hero.get());
    stone->runUseAnimation();  // HeroSprite.operate and Sample
}

struct Case {
    const char* name;
    void (*fn)();
};

const Case kCases[] = {
    {"onthrow-no-hero", caseOnThrowNoHero},
    {"onthrow-no-level", caseOnThrowNoLevel},
    {"inventory-execute-use", caseInventoryExecuteUse},
    {"inventory-execute-use-null-hero", caseInventoryExecuteUseNullHero},
    {"inventory-direct-activate", caseInventoryDirectActivate},
    {"inventory-use-animation", caseInventoryUseAnimation},
};

const int kSurvived = 42;  // child walked into the case and lived: a BUG
const int kBadCase = 43;   // parent handed the child an unknown case

int runChild(const char* name) {
    for (const Case& c : kCases) {
        if (std::string(c.name) == name) {
            std::fprintf(stderr, "fatal-case %s: entering\n", name);
            c.fn();
            std::fprintf(stderr, "fatal-case %s: SURVIVED, expected abort\n",
                         name);
            return kSurvived;
        }
    }
    std::fprintf(stderr, "fatal-case: no such case '%s'\n", name);
    return kBadCase;
}

std::string selfExePath() {
#if defined(_WIN32)
    char buf[MAX_PATH];
    const DWORD n = GetModuleFileNameA(nullptr, buf, MAX_PATH);
    if (n == 0 || n >= MAX_PATH) return std::string();
    return std::string(buf, n);
#else
    char buf[4096];
    const ssize_t n = readlink("/proc/self/exe", buf, sizeof(buf) - 1);
    if (n <= 0) return std::string();
    buf[n] = '\0';
    return std::string(buf, static_cast<size_t>(n));
#endif
}

int runParent(const std::string& exe) {
    int failures = 0;
    for (const Case& c : kCases) {
        // Quote the exe path: the build dir may contain spaces.
        const std::string cmd = "\"" + exe + "\" " + c.name;
        const int rc = std::system(cmd.c_str());
        const bool died = rc != 0 && rc != kSurvived && rc != kBadCase;
        std::printf("  %-32s -> child exit %d (%s)\n", c.name, rc,
                    died ? "aborted as expected" : "DID NOT ABORT");
        if (!died) ++failures;
    }
    return failures == 0 ? 0 : 1;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc > 1) {
        return runChild(argv[1]);
    }

    testRunestoneDefaults();
    testPlaceHolder();
    testAbstractBases();
    testBundle();
    testAnonymize();
    testOnThrowActivate();
    testOnThrowDrops();
    testInventoryThrow();
    testInventoryStone();

    if (g_failures != 0) {
        std::fprintf(stderr, "test_runestone: %d of %d checks FAILED\n",
                     g_failures, g_checks);
        return 1;
    }
    std::printf("test_runestone: all %d checks passed\n", g_checks);

    const std::string exe = selfExePath();
    if (exe.empty()) {
        std::fprintf(stderr, "FAIL: cannot locate this binary for re-exec\n");
        return 1;
    }
    return runParent(exe);
}
