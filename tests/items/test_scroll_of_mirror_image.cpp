// Unit tests for items.scrolls.ScrollOfMirrorImage
// (src/game/.../items/scrolls/ScrollOfMirrorImage.{h,cpp}).
//
// WHAT THIS PINS:
//  1. Fields and unknown text: Scroll's stackable/READ action, the Java
//     initializer (no field is set, so bones stays false), NIMAGES = 2, and
//     the unknown rune name/desc inherited from Scroll.
//  2. Identity: the JVM binary name, registry resolution/newInstance, and the
//     isInstanceOf chain ScrollOfMirrorImage -> Scroll -> Item. Java's
//     superclass is Scroll directly (unlike the InventoryScroll scrolls).
//  3. Messages: the full superclass chain plus the scroll's own name/desc/
//     copies/no_copies keys.
//  4. spawnImages(): the real respawn-point scan over PathFinder.NEIGHBOURS9
//     and Level.passable -- no passable neighbour spawns nothing, and the
//     nImages == 0 loop guard spawns nothing even when a cell is free. The
//     MirrorImage spawn itself is a documented loud stub and is not called.
//  5. doRead() in the no-space case: the scroll is identified (the backpack
//     detach, GLog, Sample and readAnimation are unported).
//  6. value()/energyVal(): 30 * quantity once known, Scroll's price
//     otherwise (both formulas coincide here), 6 * quantity.
//  7. The Bundle round trip: Item's key set/order and registry restore.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfMirrorImage.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace items = spdn::items;
namespace scrolls = items::scrolls;
namespace levels = spdn::levels;
namespace messages = spdn::messages;
namespace hero_ns = spdn::actors::hero;

const char* const kName =
    "com.shatteredpixel.shatteredpixeldungeon.items.scrolls."
    "ScrollOfMirrorImage";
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

// The smallest concrete Level: Level is abstract in Java and here.
class TestLevel final : public levels::Level {
public:
    const char* javaClassName() const override {
        return "com.test.TestLevel";
    }

protected:
    bool build() override { return true; }
    void createMobs() override {}
    void createItems() override {}
};

// ---------------------------------------------------------------------------
// Fields, actions, unknown text
// ---------------------------------------------------------------------------
void testFieldsAndUnknownText() {
    scrolls::ScrollOfMirrorImage scroll;

    check(scroll.stackable, "stackable (Scroll)");
    check(!scroll.bones, "bones keeps Scroll's default");
    check(!scroll.unique, "not unique");
    check(scroll.talentFactor == 1.0f, "talentFactor keeps the default 1");
    check(scroll.talentChance == 1.0f, "talentChance keeps the default 1");
    check(!scroll.isUpgradable(), "not upgradable (Scroll)");
    checkStr(scroll.defaultAction(), "READ", "default action READ");

    const spd::ArrayList<spd::String> actions = scroll.actions(nullptr);
    checkEq(actions.size(), 3, "actions: DROP, THROW, READ");
    if (actions.size() == 3) {
        checkStr(actions.get(0), "DROP", "action 0");
        checkStr(actions.get(1), "THROW", "action 1");
        checkStr(actions.get(2), "READ", "action 2");
    }

    checkEq(scrolls::ScrollOfMirrorImage::NIMAGES, 2, "NIMAGES = 2");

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
    scrolls::ScrollOfMirrorImage scroll;
    checkStr(spd::String(scroll.javaClassName()), kName, "javaClassName");

    check(scroll.isInstanceOf(kName), "isInstanceOf itself");
    check(scroll.isInstanceOf(kScroll), "isInstanceOf Scroll");
    check(scroll.isInstanceOf(kItem), "isInstanceOf Item");
    check(!scroll.isInstanceOf(kDagger), "not a Dagger");

    // Java: ScrollOfMirrorImage extends Scroll directly -- no InventoryScroll.
    const messages::MessageClass* c = scroll.messageClass();
    check(c != nullptr, "messageClass non-null");
    if (c != nullptr) {
        check(std::string(c->name) == kName, "chain: ScrollOfMirrorImage");
        c = c->superclass;
    }
    check(c != nullptr, "chain: has a superclass");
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

    // The chain is functional, not just structural.
    checkStr(messages::Messages::get(scroll.messageClass(), "name"),
             "scroll of mirror image", "Messages: name");
    checkStr(messages::Messages::get(scroll.messageClass(), "copies"),
             "The scroll forms mirror images of you.", "Messages: copies");
    checkStr(messages::Messages::get(scroll.messageClass(), "no_copies"),
             "The scroll attempts to create mirror images of you, but they "
             "have nowhere to go.",
             "Messages: no_copies");
    checkStr(messages::Messages::get(scroll.messageClass(), "desc"),
             "The incantation on this scroll will create two illusory twins "
             "of the reader. These mirror images act as weaker clones of the "
             "reader, and will chase down their enemies. They have no "
             "durability however, and will fade upon taking damage.",
             "Messages: desc");

    check(spd::findClass(kName) != nullptr,
          "registry resolves ScrollOfMirrorImage");
    spd::Bundlable* const raw = spd::newInstance(kName);
    check(raw != nullptr, "newInstance(ScrollOfMirrorImage)");
    if (raw != nullptr) {
        const spd::Ref<scrolls::ScrollOfMirrorImage> made(
            static_cast<scrolls::ScrollOfMirrorImage*>(raw));
        checkStr(spd::String(made->javaClassName()), kName,
                 "newInstance class");
    }
}

// ---------------------------------------------------------------------------
// spawnImages: the real respawn-point scan, short of the MirrorImage spawn
// ---------------------------------------------------------------------------
void testSpawnImages() {
    spd::Ref<TestLevel> level = spd::makeRef<TestLevel>();
    level->setSize(5, 5);
    spdn::Dungeon::level = level;

    hero_ns::Hero hero;
    hero.pos = 12;

    // setSize leaves passable false: no free neighbouring cell.
    checkEq(scrolls::ScrollOfMirrorImage::spawnImages(&hero, 2), 0,
            "no passable neighbour -> no images");

    // A free cell exists, but zero images were requested: the loop guard
    // keeps the MirrorImage stub unreached.
    level->passable[12] = 1;
    checkEq(scrolls::ScrollOfMirrorImage::spawnImages(&hero, 0), 0,
            "nImages == 0 -> no spawn even with a free cell");

    spdn::Dungeon::level = nullptr;
}

// ---------------------------------------------------------------------------
// doRead: the no-space branch is representable
// ---------------------------------------------------------------------------
void testDoReadNoSpace() {
    spd::Ref<TestLevel> level = spd::makeRef<TestLevel>();
    level->setSize(5, 5);
    spdn::Dungeon::level = level;

    hero_ns::Hero hero;
    hero.pos = 12;

    const spd::Ref<scrolls::ScrollOfMirrorImage> scroll =
        spd::makeRef<scrolls::ScrollOfMirrorImage>();
    scroll->execute(&hero, scroll->defaultAction());  // READ -> doRead()

    check(scroll->isKnown(), "doRead identifies the scroll");
    checkStr(scroll->name(), "scroll of mirror image",
             "doRead leaves a known scroll");

    // Clear the static curUser borrow before the stack hero dies.
    scroll->setCurrent(nullptr);
    spdn::Dungeon::level = nullptr;
}

// ---------------------------------------------------------------------------
// Known text and price
// ---------------------------------------------------------------------------
void testKnownTextAndValue() {
    scrolls::ScrollOfMirrorImage scroll;
    scroll.quantity(2);

    // Scroll's fallback branch and the known branch share the formula.
    checkEq(scroll.value(), 60, "value = 30*quantity");
    checkEq(scroll.energyVal(), 12, "energyVal = 6*quantity");

    scroll.identify(true);
    check(scroll.isKnown(), "identify() makes the class known");
    check(scroll.isIdentified(), "isIdentified follows isKnown");
    checkStr(scroll.name(), "scroll of mirror image", "known name");
    const spd::String knownDesc = scroll.desc();
    checkStr(knownDesc,
             "The incantation on this scroll will create two illusory twins "
             "of the reader. These mirror images act as weaker clones of the "
             "reader, and will chase down their enemies. They have no "
             "durability however, and will fade upon taking damage.",
             "known desc");
    checkStr(scroll.info(), knownDesc.c_str(), "known info is desc");
    checkEq(scroll.value(), 60, "known value = 30*quantity");
}

// ---------------------------------------------------------------------------
// Save format
// ---------------------------------------------------------------------------
void testBundle() {
    scrolls::ScrollOfMirrorImage scroll;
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
        const spd::Ref<scrolls::ScrollOfMirrorImage> restored(
            static_cast<scrolls::ScrollOfMirrorImage*>(raw));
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
    // (Scroll's ItemStatusHandler seam), exactly like Java. doRead() then
    // identifies it for the rest of the run.
    testFieldsAndUnknownText();
    testSpawnImages();
    testDoReadNoSpace();
    testIdentity();
    testKnownTextAndValue();
    testBundle();

    if (g_failures == 0) {
        std::printf("test_scroll_of_mirror_image: all %d checks passed\n",
                    g_checks);
        return 0;
    }
    std::fprintf(stderr,
                 "test_scroll_of_mirror_image: %d of %d checks FAILED\n",
                 g_failures, g_checks);
    return 1;
}
