// Unit tests for com.shatteredpixel.shatteredpixeldungeon.items.Waterskin.
//
// WHAT THIS PINS:
//  1. Java's instance initializer (:49-55): unique, DRINK is the default
//     action, volume starts at 0, and the item is never upgradable but always
//     identified.
//  2. The volume state machine: fill()/empty()/isFull() and collectDew()'s
//     clamp at MAX_VOLUME = 20 (a dewdrop that overfills a nearly-full skin
//     stops at 20, exactly like Java's `if (volume >= MAX_VOLUME)`).
//  3. actions(): DRINK is offered only while volume > 0.
//  4. The Messages surface: name/actionName/info/status resolve against the
//     real baked text data, with the Item -> Waterskin class chain.
//  5. The save format: Item's keys in order, then "volume", and a round-trip
//     through the class registry via duplicate().
//  6. The -fno-rtti identity chain Waterskin -> Item -> java.lang.Object.
//  7. execute(DRINK) on an empty skin is the harmless path (Java only logs
//     there; GLog is unported).
//
// NO JAVA GOLDEN: constructing Waterskin in Java drags in the whole
// item/hero/scene graph, so the values are asserted directly against
// Waterskin.java and the baked messages instead (the test_item approach).
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Waterskin.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Dagger.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace items = spdn::items;

const char* const kWaterskin =
    "com.shatteredpixel.shatteredpixeldungeon.items.Waterskin";
const char* const kItem =
    "com.shatteredpixel.shatteredpixeldungeon.items.Item";

// Waterskin.java messages, verbatim from the baked English data.
const char* const kDesc =
    "A container for liquid, made from leather and string, sealed with a cork "
    "stopper.";
const char* const kDescWater =
    "Right now the waterskin just contains some plain drinking water. Surely "
    "there is something in the dungeon that the waterskin could store "
    "instead.";
const char* const kDescHeal =
    "The waterskin is currently being used to store healing water. The more "
    "full the waterskin is, the more you will be instantly healed when drinking "
    "from it. You will only drink as much as you need.";
const char* const kDescFull =
    "The full waterskin seems to radiate energy, perhaps it can be used to "
    "bless another survival item?";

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

void checkStr(const spd::String& got, const spd::String& want,
              const char* what) {
    ++g_checks;
    if (!got.equals(want)) {
        std::fprintf(stderr, "FAIL: %s\n  got  \"%s\"\n  want \"%s\"\n", what,
                     got.c_str(), want.c_str());
        ++g_failures;
    }
}

void testDefaults() {
    items::Waterskin ws;
    checkEq(items::Waterskin::MAX_VOLUME, 20, "MAX_VOLUME is 20");
    checkEq(ws.volume, 0, "volume starts at 0");
    check(!ws.isFull(), "an empty skin is not full");
    check(ws.unique, "waterskin is unique");
    checkStr(ws.defaultAction(), "DRINK", "default action is DRINK");
    check(!ws.isUpgradable(), "waterskin is not upgradable");
    check(ws.isIdentified(), "waterskin is always identified");
    check(ws.isInstanceOf(kWaterskin), "isInstanceOf itself");
    check(ws.isInstanceOf(kItem), "isInstanceOf Item");
    check(!ws.isInstanceOf(
              "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
              "Dagger"),
          "not a Dagger");
}

void testVolumeState() {
    items::Waterskin ws;
    ws.fill();
    checkEq(ws.volume, 20, "fill sets 20");
    check(ws.isFull(), "filled skin is full");

    ws.empty();
    checkEq(ws.volume, 0, "empty clears the volume");
    check(!ws.isFull(), "emptied skin is not full");

    ws.volume = 19;
    check(!ws.isFull(), "19 is not full");
    ws.volume = 20;
    check(ws.isFull(), "20 is full");
    ws.volume = 21;
    check(ws.isFull(), "isFull is >= MAX_VOLUME");
}

void testCollectDew() {
    items::Waterskin ws;
    items::Item dew;
    dew.quantity(5);
    ws.collectDew(dew);
    checkEq(ws.volume, 5, "collectDew adds the drop quantity");

    dew.quantity(10);
    ws.collectDew(dew);
    checkEq(ws.volume, 15, "collectDew accumulates");

    dew.quantity(10);
    ws.collectDew(dew);
    checkEq(ws.volume, 20, "collectDew clamps at MAX_VOLUME");
    check(ws.isFull(), "clamped skin is full");

    dew.quantity(1);
    ws.collectDew(dew);
    checkEq(ws.volume, 20, "collectDew on a full skin stays at 20");
}

void testActions() {
    items::Waterskin ws;
    const spd::ArrayList<spd::String> empty = ws.actions(nullptr);
    checkEq(empty.size(), 2, "empty skin offers DROP and THROW only");
    checkStr(empty.get(0), "DROP", "action 0 is DROP");
    checkStr(empty.get(1), "THROW", "action 1 is THROW");

    ws.volume = 1;
    const spd::ArrayList<spd::String> withWater = ws.actions(nullptr);
    checkEq(withWater.size(), 3, "a filled skin also offers DRINK");
    checkStr(withWater.get(2), "DRINK", "DRINK is appended last");
}

void testMessages() {
    items::Waterskin ws;
    checkStr(ws.name(), "waterskin", "name");
    checkStr(ws.actionName(items::Waterskin::AC_DRINK, nullptr), "DRINK",
             "actionName(DRINK)");

    const spdn::messages::MessageClass* c = ws.messageClass();
    check(c != nullptr, "messageClass non-null");
    check(c->name != nullptr && std::string(c->name) == kWaterskin,
          "messageClass name is Waterskin");
    check(c->superclass != nullptr && std::string(c->superclass->name) == kItem,
          "messageClass superclass is Item");
}

void testInfoAndStatus() {
    items::Waterskin ws;
    checkStr(ws.status(), "0/20", "status at 0");
    checkStr(ws.info(), spd::String(kDesc) + "\n\n" + kDescWater,
             "info with plain water");

    ws.volume = 7;
    checkStr(ws.status(), "7/20", "status at 7");
    checkStr(ws.info(), spd::String(kDesc) + "\n\n" + kDescHeal,
             "info with healing water");

    ws.fill();
    checkStr(ws.status(), "20/20", "status at max");
    checkStr(ws.info(),
             spd::String(kDesc) + "\n\n" + kDescHeal + "\n\n" + kDescFull,
             "info appends desc_full when full");
}

void testBundle() {
    items::Waterskin ws;
    ws.volume = 7;
    ws.quantity(2);
    ws.levelKnown = true;

    spd::Bundle b;
    ws.storeInBundle(b);

    const std::vector<std::string> keys = b.getKeys();
    const std::vector<std::string> want = {"quantity", "level", "levelKnown",
                                           "cursed", "cursedKnown",
                                           "kept_lost", "volume"};
    check(keys == want, "Waterskin save keys: Item's then volume");
    checkEq(b.getInt("volume"), 7, "saved volume");

    items::Waterskin restored;
    restored.restoreFromBundle(b);
    checkEq(restored.volume, 7, "restored volume");
    checkEq(restored.quantity(), 2, "restored quantity");
    check(restored.levelKnown, "restored levelKnown");

    // A missing volume key restores Java's optInt default, 0.
    spd::Bundle noVolume;
    noVolume.putInt("quantity", 1);
    items::Waterskin fromNoVolume;
    fromNoVolume.volume = 5;
    fromNoVolume.restoreFromBundle(noVolume);
    checkEq(fromNoVolume.volume, 0, "missing volume restores 0");
}

void testRegistryIdentity() {
    check(spd::findClass(kWaterskin) != nullptr,
          "registry resolves Waterskin");

    spd::Bundlable* const raw = spd::newInstance(kWaterskin);
    check(raw != nullptr, "newInstance(Waterskin)");
    if (raw == nullptr) return;
    const spd::Ref<items::Waterskin> ws(static_cast<items::Waterskin*>(raw));
    checkStr(spd::String(ws->javaClassName()), kWaterskin,
             "constructed javaClassName");

    ws->volume = 9;
    const spd::Ref<items::Item> dupe = ws->duplicate();
    check(dupe != nullptr, "duplicate through the registry");
    if (dupe != nullptr) {
        checkEq(dupe->quantity(), ws->quantity(), "duplicate quantity");
        checkStr(spd::String(dupe->javaClassName()), kWaterskin,
                 "duplicate is a Waterskin");
        checkEq(static_cast<items::Waterskin*>(dupe.get())->volume, 9,
                "duplicate keeps volume");
    }
}

void testExecuteEmpty() {
    const spd::Ref<items::Waterskin> ws = spd::makeRef<items::Waterskin>();
    // Java only logs here; GLog is unported, so the call must simply return.
    ws->execute(nullptr, items::Waterskin::AC_DRINK);
    // A non-DRINK action falls through Item::execute's dispatch untouched.
    ws->execute(nullptr, "WAIT");
    checkEq(ws->volume, 0, "execute on an empty skin changes nothing");
}

}  // namespace

int main() {
    testDefaults();
    testVolumeState();
    testCollectDew();
    testActions();
    testMessages();
    testInfoAndStatus();
    testBundle();
    testRegistryIdentity();
    testExecuteEmpty();

    if (g_failures == 0) {
        std::printf("test_waterskin: all %d checks passed\n", g_checks);
        return 0;
    }
    std::fprintf(stderr, "test_waterskin: %d of %d checks FAILED\n", g_failures,
                 g_checks);
    return 1;
}
