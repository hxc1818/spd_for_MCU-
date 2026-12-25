// Unit tests for items.scrolls.ScrollOfUpgrade
// (src/game/.../items/scrolls/ScrollOfUpgrade.{h,cpp}).
//
// WHAT THIS PINS:
//  1. Fields and unknown text: Scroll's stackable/READ action, the
//     ScrollOfUpgrade initializer (unique, talentFactor = 2), and the unknown
//     rune name/desc inherited from Scroll.
//  2. Identity: the JVM binary name, registry resolution/newInstance, and the
//     isInstanceOf chain ScrollOfUpgrade -> InventoryScroll -> Scroll -> Item.
//     InventoryScroll is a Java-only abstract base; the port models it in
//     messageClass()/isInstanceOf() without a C++ class (see the header).
//  3. Messages: the full superclass chain, inv_title from ScrollOfUpgrade, the
//     InventoryScroll warning via the chain, and the curse messages.
//  4. usableOnItem(): upgradable items only (a scroll is not upgradable).
//  5. upgradeItem(): the Weapon/Armor/Wand/Ring dispatch (each real upgrade()
//     override runs, weapons and armor clear the curse), a plain Item, the
//     returned reference, and Statistics.upgradesUsed.
//  6. value()/energyVal(): the inherited Scroll price while unknown, then
//     50*quantity / 10*quantity once the class is known.
//  7. The Bundle round trip: Item's key set/order and registry restore.
//
// The unported hooks (WndUpgrade, WndBag, GLog, Badges, Catalog, Degrade, the
// sprite particles) are guarded or skipped in the port, so upgradeItem() runs
// headless. doRead()/onItemSelected() are loud stubs and are not called.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/generated_armor_pieces.generated.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/generated_rings.generated.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfUpgrade.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/generated_wands.generated.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Dagger.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace items = spdn::items;
namespace scrolls = items::scrolls;

const char* const kName =
    "com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfUpgrade";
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
// Fields and the unknown text
// ---------------------------------------------------------------------------
void testFieldsAndUnknownText() {
    scrolls::ScrollOfUpgrade scroll;

    check(scroll.stackable, "stackable (Scroll)");
    check(!scroll.bones, "bones keeps Scroll's default (Java does not set it)");
    check(scroll.unique, "unique = true");
    check(scroll.talentFactor == 2.0f, "talentFactor = 2f");
    check(!scroll.isUpgradable(), "not upgradable itself (Scroll)");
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
// Identity and the Messages chain
// ---------------------------------------------------------------------------
void testIdentity() {
    scrolls::ScrollOfUpgrade scroll;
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
        check(std::string(c->name) == kName, "chain: ScrollOfUpgrade");
        c = c->superclass;
    }
    check(c != nullptr, "chain: has a superclass");
    if (c != nullptr) {
        check(std::string(c->name) == kInventoryScroll, "chain: InventoryScroll");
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
    // ScrollOfUpgrade, warning only on the Java-only InventoryScroll base, and
    // the curse texts on ScrollOfUpgrade itself.
    checkStr(spdn::messages::Messages::get(scroll.messageClass(), "inv_title"),
             "Upgrade an item", "Messages: ScrollOfUpgrade.inv_title");
    checkStr(spdn::messages::Messages::get(scroll.messageClass(), "warning"),
             "Do you really want to cancel this scroll usage? The scroll "
             "wasn't previously identified, so it will be consumed anyway.",
             "Messages: InventoryScroll.warning via the chain");
    checkStr(spdn::messages::Messages::get(scroll.messageClass(),
                                          "weaken_curse"),
             "The scroll of upgrade weakens the curse on your item.",
             "Messages: weaken_curse");
    checkStr(spdn::messages::Messages::get(scroll.messageClass(),
                                          "remove_curse"),
             "The scroll of upgrade cleanses the curse on your item!",
             "Messages: remove_curse");

    check(spd::findClass(kName) != nullptr, "registry resolves ScrollOfUpgrade");
    spd::Bundlable* const raw = spd::newInstance(kName);
    check(raw != nullptr, "newInstance(ScrollOfUpgrade)");
    if (raw != nullptr) {
        const spd::Ref<scrolls::ScrollOfUpgrade> made(
            static_cast<scrolls::ScrollOfUpgrade*>(raw));
        checkStr(spd::String(made->javaClassName()), kName,
                 "newInstance class");
    }
}

// ---------------------------------------------------------------------------
// usableOnItem
// ---------------------------------------------------------------------------
void testUsableOnItem() {
    scrolls::ScrollOfUpgrade scroll;

    items::Item item;
    check(scroll.usableOnItem(item), "a plain Item is upgradable");

    items::weapon::melee::Dagger dagger;
    check(scroll.usableOnItem(dagger), "a Dagger is upgradable");

    // Scroll::isUpgradable() is false, so the scroll itself is not selectable.
    check(!scroll.usableOnItem(scroll), "a scroll is not upgradable");
}

// ---------------------------------------------------------------------------
// upgradeItem
// ---------------------------------------------------------------------------
void testUpgradeItem() {
    spdn::Badges::loadGlobal();
    spdn::Badges::reset();
    spdn::Statistics::upgradesUsed = 0;
    scrolls::ScrollOfUpgrade scroll;

    items::Item item;
    items::Item& out = scroll.upgradeItem(item);
    check(&out == &item, "upgradeItem returns the same item");
    checkEq(item.level(), 1, "plain item upgraded by one");
    checkEq(spdn::Statistics::upgradesUsed, 1, "upgradesUsed counted");

    items::weapon::melee::Dagger dagger;
    dagger.cursed = true;
    scroll.upgradeItem(dagger);
    checkEq(dagger.level(), 1, "weapon upgraded by one");
    check(!dagger.cursed, "Weapon::upgrade clears the curse");

    items::armor::LeatherArmor armor;
    armor.cursed = true;
    scroll.upgradeItem(armor);
    checkEq(armor.level(), 1, "armor upgraded by one");
    check(!armor.cursed, "Armor::upgrade clears the curse");

    items::wands::WandOfCorrosion wand;
    const int wandLevel = wand.level();
    scroll.upgradeItem(wand);
    checkEq(wand.level(), wandLevel + 1, "wand upgraded by one");

    items::rings::RingOfAccuracy ring;
    scroll.upgradeItem(ring);
    checkEq(ring.level(), 1, "ring upgraded by one");

    checkEq(spdn::Statistics::upgradesUsed, 5, "upgradesUsed counted every time");
}

// ---------------------------------------------------------------------------
// Known text and price
// ---------------------------------------------------------------------------
void testKnownTextAndValue() {
    scrolls::ScrollOfUpgrade scroll;
    scroll.quantity(2);

    // Still unknown: the inherited Scroll formulas.
    checkEq(scroll.value(), 60, "unknown value = Scroll's 30*quantity");
    checkEq(scroll.energyVal(), 12, "unknown energyVal = Scroll's 6*quantity");

    scroll.identify(true);
    check(scroll.isKnown(), "identify() makes the class known");
    check(scroll.isIdentified(), "isIdentified follows isKnown");
    checkStr(scroll.name(), "scroll of upgrade", "known name");
    checkEq(scroll.value(), 100, "known value = 50*quantity");
    checkEq(scroll.energyVal(), 20, "known energyVal = 10*quantity");
}

// ---------------------------------------------------------------------------
// Save format
// ---------------------------------------------------------------------------
void testBundle() {
    scrolls::ScrollOfUpgrade scroll;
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
        const spd::Ref<scrolls::ScrollOfUpgrade> restored(
            static_cast<scrolls::ScrollOfUpgrade*>(raw));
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
    testUsableOnItem();
    testUpgradeItem();
    testKnownTextAndValue();
    testBundle();

    if (g_failures == 0) {
        std::printf("test_scroll_of_upgrade: all %d checks passed\n",
                    g_checks);
        return 0;
    }
    std::fprintf(stderr, "test_scroll_of_upgrade: %d of %d checks FAILED\n",
                 g_failures, g_checks);
    return 1;
}
