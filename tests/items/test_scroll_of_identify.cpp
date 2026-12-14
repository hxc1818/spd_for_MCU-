// Unit tests for items.scrolls.ScrollOfIdentify
// (src/game/.../items/scrolls/ScrollOfIdentify.{h,cpp}).
//
// WHAT THIS PINS:
//  1. Identity: the JVM binary name, registry resolution/newInstance, and the
//     isInstanceOf chain ScrollOfIdentify -> InventoryScroll -> Scroll -> Item.
//     InventoryScroll is a Java-only abstract base; the port models it in
//     messageClass()/isInstanceOf() without a C++ class (see the header).
//  2. Messages: the full superclass chain, the unknown rune name/desc
//     inherited from Scroll, and the real name/desc after identification.
//  3. The Java initializer (bones) and Scroll's inherited stackable/READ
//     action.
//  4. usableOnItem(): only unidentified items.
//  5. IDItem()/onItemSelected(): the target's identify() runs, including the
//     virtual Weapon override; the unported GLog/Badges/ShardOfOblivion hooks
//     do not change the item state.
//  6. value()/energyVal(): 30 * quantity in both branches (Scroll's price is
//     the same formula), 6 * quantity.
//  7. The Bundle round trip: Item's key set/order and registry restore.
//
// doRead() is a documented loud stub (Bag/GameScene/WndBag are unported), so
// it is not called here.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfIdentify.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Dagger.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace items = spdn::items;
namespace scrolls = items::scrolls;

const char* const kName =
    "com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfIdentify";
const char* const kInventoryScroll =
    "com.shatteredpixel.shatteredpixeldungeon.items.scrolls.InventoryScroll";
const char* const kScroll =
    "com.shatteredpixel.shatteredpixeldungeon.items.scrolls.Scroll";
const char* const kItem =
    "com.shatteredpixel.shatteredpixeldungeon.items.Item";
const char* const kDagger =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Dagger";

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
        std::fprintf(stderr, "FAIL: %s\n  got  \"%s\"\n  want \"%s\"\n", what,
                     got.c_str(), want);
        ++g_failures;
    }
}

// ---------------------------------------------------------------------------
// Identity and the Messages chain
// ---------------------------------------------------------------------------
void testIdentity() {
    scrolls::ScrollOfIdentify scroll;
    checkStr(spd::String(scroll.javaClassName()), kName, "javaClassName");

    check(scroll.isInstanceOf(kName), "isInstanceOf itself");
    check(scroll.isInstanceOf(kInventoryScroll),
          "isInstanceOf InventoryScroll (Java chain)");
    check(scroll.isInstanceOf(kScroll), "isInstanceOf Scroll");
    check(scroll.isInstanceOf(kItem), "isInstanceOf Item");
    check(!scroll.isInstanceOf(kDagger), "not a Dagger");

    const spdn::messages::MessageClass* c = scroll.messageClass();
    check(c != nullptr, "messageClass non-null");
    if (c != nullptr) {
        check(std::string(c->name) == kName, "chain: ScrollOfIdentify");
        c = c->superclass;
    }
    check(c != nullptr, "chain: has a superclass");
    if (c != nullptr) {
        check(std::string(c->name) == kInventoryScroll,
              "chain: InventoryScroll");
        c = c->superclass;
    }
    if (c != nullptr) {
        check(std::string(c->name) == kScroll, "chain: Scroll");
        c = c->superclass;
    }
    if (c != nullptr) {
        check(std::string(c->name) == kItem, "chain: Item");
        c = c->superclass;
    }
    if (c != nullptr) {
        check(std::string(c->name) == "java.lang.Object", "chain: Object");
        check(c->superclass == nullptr, "chain: Object has no superclass");
    }

    // The chain is functional, not just structural: inv_title lives on
    // ScrollOfIdentify and warning only on the Java-only InventoryScroll base.
    checkStr(spdn::messages::Messages::get(scroll.messageClass(), "inv_title"),
             "Identify an item",
             "Messages: ScrollOfIdentify.inv_title");
    checkStr(spdn::messages::Messages::get(scroll.messageClass(), "warning"),
             "Do you really want to cancel this scroll usage? The scroll "
             "wasn't previously identified, so it will be consumed anyway.",
             "Messages: InventoryScroll.warning via the chain");

    check(spd::findClass(kName) != nullptr,
          "registry resolves ScrollOfIdentify");
    spd::Bundlable* const raw = spd::newInstance(kName);
    check(raw != nullptr, "newInstance(ScrollOfIdentify)");
    if (raw != nullptr) {
        const spd::Ref<scrolls::ScrollOfIdentify> made(
            static_cast<scrolls::ScrollOfIdentify*>(raw));
        checkStr(spd::String(made->javaClassName()), kName,
                 "newInstance class");
    }
}

// ---------------------------------------------------------------------------
// Fields, actions, unknown text
// ---------------------------------------------------------------------------
void testFieldsAndUnknownText() {
    scrolls::ScrollOfIdentify scroll;

    check(scroll.stackable, "stackable (Scroll)");
    check(scroll.bones, "bones = true");
    check(!scroll.unique, "not unique");
    check(!scroll.isUpgradable(), "not upgradable (Scroll)");
    checkStr(scroll.defaultAction(), "READ", "default action READ");

    const spd::ArrayList<spd::String> actions = scroll.actions(nullptr);
    checkEq(actions.size(), 3, "actions: DROP, THROW, READ");
    if (actions.size() == 3) {
        checkStr(actions.get(0), "DROP", "action 0");
        checkStr(actions.get(1), "THROW", "action 1");
        checkStr(actions.get(2), "READ", "action 2");
    }

    // Scroll's handler==null branch: the rune is KAUNAN and both name and
    // description resolve through Scroll's message keys.
    check(!scroll.isKnown(), "starts unknown");
    checkStr(scroll.name(), "scroll of KAUNAN", "unknown rune name");
    const spd::String unknownDesc = scroll.desc();
    checkStr(unknownDesc,
             "An indecipherable magical rune is written on this parchment. "
             "Who knows what it will do when read aloud?",
             "unknown desc (Scroll)");
    checkStr(scroll.info(), unknownDesc.c_str(), "unknown info is desc");
}

// ---------------------------------------------------------------------------
// usableOnItem / IDItem / onItemSelected
// ---------------------------------------------------------------------------
void testIdentifyItem() {
    scrolls::ScrollOfIdentify scroll;

    items::Item item;
    check(!item.isIdentified(), "plain item starts unidentified");
    check(scroll.usableOnItem(item), "unidentified item is usable");

    scroll.onItemSelected(item);
    check(item.isIdentified(), "onItemSelected identifies the item");
    check(!scroll.usableOnItem(item), "identified item is not usable");

    items::weapon::melee::Dagger dagger;
    check(!dagger.isIdentified(), "dagger starts unidentified");
    check(scroll.usableOnItem(dagger), "unidentified dagger is usable");
    scrolls::ScrollOfIdentify::IDItem(dagger);
    check(dagger.isIdentified(),
          "IDItem identifies through the virtual Weapon::identify");
    check(!scroll.usableOnItem(dagger), "identified dagger is not usable");
}

// ---------------------------------------------------------------------------
// Known text and price
// ---------------------------------------------------------------------------
void testKnownTextAndValue() {
    scrolls::ScrollOfIdentify scroll;
    scroll.quantity(2);

    // Still unknown: Scroll::value() is the fallback branch.
    checkEq(scroll.value(), 60, "unknown value = Scroll's 30*quantity");
    checkEq(scroll.energyVal(), 12, "energyVal = 6*quantity");

    scroll.identify(true);
    check(scroll.isKnown(), "identify() makes the class known");
    check(scroll.isIdentified(), "isIdentified follows isKnown");
    checkStr(scroll.name(), "scroll of identify", "known name");
    const spd::String knownDesc = scroll.desc();
    checkStr(knownDesc,
             "This scroll permanently reveals all of the secrets of a "
             "single item.",
             "known desc");
    checkStr(scroll.info(), knownDesc.c_str(), "known info is desc");
    checkEq(scroll.value(), 60, "known value = 30*quantity");
}

// ---------------------------------------------------------------------------
// Save format
// ---------------------------------------------------------------------------
void testBundle() {
    scrolls::ScrollOfIdentify scroll;
    scroll.quantity(3);
    scroll.level(2);
    scroll.levelKnown = true;
    scroll.cursed = true;
    scroll.cursedKnown = true;

    spd::Bundle b;
    scroll.storeInBundle(b);

    const std::vector<std::string> want = {
        "quantity", "level", "levelKnown", "cursed", "cursedKnown",
        "kept_lost"};
    check(b.getKeys() == want, "save keys and order are Item's");

    b.putString("__className", kName);
    spd::Bundle parent;
    parent.putBundle("it", b);
    spd::Bundlable* const raw = parent.get("it");
    check(raw != nullptr, "Bundle.get restores through the registry");
    if (raw != nullptr) {
        const spd::Ref<scrolls::ScrollOfIdentify> restored(
            static_cast<scrolls::ScrollOfIdentify*>(raw));
        checkStr(spd::String(restored->javaClassName()), kName,
                 "restored class");
        checkEq(restored->quantity(), 3, "restored quantity");
        checkEq(restored->level(), 2, "restored level");
        check(restored->levelKnown, "restored levelKnown");
        check(restored->cursed, "restored cursed");
        check(restored->cursedKnown, "restored cursedKnown");
    }
}

}  // namespace

int main() {
    // Unknown-text checks run first: identifying the class is global state
    // (Scroll's ItemStatusHandler seam), exactly like Java.
    testFieldsAndUnknownText();
    testIdentity();
    testIdentifyItem();
    testKnownTextAndValue();
    testBundle();

    if (g_failures == 0) {
        std::printf("test_scroll_of_identify: all %d checks passed\n",
                    g_checks);
        return 0;
    }
    std::fprintf(stderr, "test_scroll_of_identify: %d of %d checks FAILED\n",
                 g_failures, g_checks);
    return 1;
}
