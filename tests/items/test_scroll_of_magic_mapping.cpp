// Unit tests for items.scrolls.ScrollOfMagicMapping
// (src/game/.../items/scrolls/ScrollOfMagicMapping.{h,cpp}).
//
// WHAT THIS PINS:
//  1. Identity: the JVM binary name, registry resolution/newInstance, and the
//     isInstanceOf chain ScrollOfMagicMapping -> Scroll -> Item. Java extends
//     Scroll directly, so InventoryScroll is NOT in the chain (unlike
//     ScrollOfIdentify/RemoveCurse/Upgrade).
//  2. Messages: the full superclass chain, the unknown rune name/desc
//     inherited from Scroll, and the real name/desc/layout after
//     identification.
//  3. The Java initializer (only an asset icon, so bones stays false) and
//     Scroll's inherited stackable/READ action.
//  4. doRead(): the real map-reveal loop -- mapped[] is set only for
//     discoverable cells, secret terrain is discovered through
//     Level::discover(), and the scroll identifies itself. heroFOV is left
//     false, so the unported VFX/audio branch is not reached.
//  5. value(): 40 * quantity once known, Scroll's 30 * quantity otherwise.
//  6. The Bundle round trip: Item's key set/order and registry restore.
//
// discover(int) and the rendering/audio tail are documented loud stubs, so
// they are not called here.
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
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfMagicMapping.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Dagger.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace items = spdn::items;
namespace scrolls = items::scrolls;
namespace levels = spdn::levels;
namespace actors = spdn::actors;

const char* const kName =
    "com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfMagicMapping";
const char* const kScroll =
    "com.shatteredpixel.shatteredpixeldungeon.items.scrolls.Scroll";
const char* const kInventoryScroll =
    "com.shatteredpixel.shatteredpixeldungeon.items.scrolls.InventoryScroll";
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

// The smallest concrete Level: Level is abstract in Java too
// (build/createMobs/createItems are abstract).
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

// ---------------------------------------------------------------------------
// Fields, actions, unknown text
// ---------------------------------------------------------------------------
void testFieldsAndUnknownText() {
    scrolls::ScrollOfMagicMapping scroll;

    check(scroll.stackable, "stackable (Scroll)");
    check(!scroll.bones, "bones keeps Java's default false");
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
// doRead: the real map-reveal loop, then value()
// ---------------------------------------------------------------------------
void testDoRead() {
    const spd::Ref<TestLevel> level = spd::makeRef<TestLevel>();
    level->setSize(8, 8);

    // Interior cells only: Level::updateOpenSpace indexes its neighbours
    // without a bounds guard, exactly like Java, so a real level's border
    // matters. Row 3/4, columns 3..5.
    const int plain = 3 * 8 + 3;   // EMPTY, discoverable
    const int door = 3 * 8 + 4;    // SECRET_DOOR, discoverable
    const int grass = 3 * 8 + 5;   // GRASS, discoverable
    const int trap = 4 * 8 + 3;    // SECRET_TRAP, discoverable
    const int wall = 4 * 8 + 4;    // WALL, not discoverable
    const int hidden = 4 * 8 + 5;  // EMPTY, not discoverable

    level->map[plain] = levels::Terrain::EMPTY;
    level->map[door] = levels::Terrain::SECRET_DOOR;
    level->map[grass] = levels::Terrain::GRASS;
    level->map[trap] = levels::Terrain::SECRET_TRAP;
    // wall keeps setSize's WALL; hidden stays EMPTY.
    level->map[hidden] = levels::Terrain::EMPTY;

    level->discoverable.assign(64, 0);
    level->discoverable[plain] = 1;
    level->discoverable[door] = 1;
    level->discoverable[grass] = 1;
    level->discoverable[trap] = 1;
    // wall and hidden stay undiscoverable.

    spdn::Dungeon::level = level;
    spdn::Dungeon::hero = nullptr;

    actors::hero::Hero hero;
    const spd::Ref<scrolls::ScrollOfMagicMapping> scroll =
        spd::makeRef<scrolls::ScrollOfMagicMapping>();
    scroll->quantity(2);
    scroll->setCurrent(&hero);

    // Still unknown: Scroll's fallback price.
    checkEq(scroll->value(), 60, "unknown value = Scroll's 30*quantity");

    scroll->doRead();

    check(scroll->isKnown(), "doRead identifies the scroll");
    check(scroll->isIdentified(), "isIdentified follows isKnown");
    // Java's Item.detach() splits one scroll off a stack before detaching it,
    // so the original keeps quantity-1 and the known price is 40 * that.
    // (The pre-Wave-56 port skipped the detach entirely, which is why this
    // used to read 80 at quantity 2.)
    checkEq(scroll->quantity(), 1, "doRead detached one scroll from the stack");
    checkEq(scroll->value(), 40, "known value = 40 * remaining quantity");

    checkEq(level->mapped[plain], 1, "mapped: discoverable empty");
    checkEq(level->mapped[door], 1, "mapped: discoverable secret door");
    checkEq(level->mapped[grass], 1, "mapped: discoverable grass");
    checkEq(level->mapped[trap], 1, "mapped: discoverable secret trap");
    checkEq(level->mapped[wall], 0, "not mapped: non-discoverable wall");
    checkEq(level->mapped[hidden], 0, "not mapped: non-discoverable empty");

    checkEq(level->map[door], levels::Terrain::DOOR,
            "secret door discovered to DOOR");
    checkEq(level->map[trap], levels::Terrain::TRAP,
            "secret trap discovered to TRAP");
    checkEq(level->map[plain], levels::Terrain::EMPTY,
            "plain discoverable cell keeps its terrain");
    checkEq(level->map[grass], levels::Terrain::GRASS,
            "grass discoverable cell keeps its terrain");

    // Clear the static borrows before the stack hero dies.
    scroll->setCurrent(nullptr);
    spdn::Dungeon::level = nullptr;
}

// ---------------------------------------------------------------------------
// Identity and the Messages chain
// ---------------------------------------------------------------------------
void testIdentity() {
    scrolls::ScrollOfMagicMapping scroll;
    checkStr(spd::String(scroll.javaClassName()), kName, "javaClassName");

    check(scroll.isInstanceOf(kName), "isInstanceOf itself");
    check(scroll.isInstanceOf(kScroll), "isInstanceOf Scroll");
    check(scroll.isInstanceOf(kItem), "isInstanceOf Item");
    check(!scroll.isInstanceOf(kInventoryScroll),
          "Java extends Scroll directly, not InventoryScroll");
    check(!scroll.isInstanceOf(kDagger), "not a Dagger");

    const spdn::messages::MessageClass* c = scroll.messageClass();
    check(c != nullptr, "messageClass non-null");
    if (c != nullptr) {
        check(std::string(c->name) == kName, "chain: ScrollOfMagicMapping");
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
    checkStr(spdn::messages::Messages::get(scroll.messageClass(), "name"),
             "scroll of magic mapping", "Messages: name");
    checkStr(spdn::messages::Messages::get(scroll.messageClass(), "layout"),
             "You are now aware of the level layout.", "Messages: layout");
    const spd::String desc =
        spdn::messages::Messages::get(scroll.messageClass(), "desc");
    check(desc.indexOf("revealing all hidden secrets") >= 0,
          "Messages: desc comes from ScrollOfMagicMapping");

    check(spd::findClass(kName) != nullptr,
          "registry resolves ScrollOfMagicMapping");
    spd::Bundlable* const raw = spd::newInstance(kName);
    check(raw != nullptr, "newInstance(ScrollOfMagicMapping)");
    if (raw != nullptr) {
        const spd::Ref<scrolls::ScrollOfMagicMapping> made(
            static_cast<scrolls::ScrollOfMagicMapping*>(raw));
        checkStr(spd::String(made->javaClassName()), kName,
                 "newInstance class");
    }
}

// ---------------------------------------------------------------------------
// Save format
// ---------------------------------------------------------------------------
void testBundle() {
    scrolls::ScrollOfMagicMapping scroll;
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
        const spd::Ref<scrolls::ScrollOfMagicMapping> restored(
            static_cast<scrolls::ScrollOfMagicMapping*>(raw));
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
    testDoRead();
    testIdentity();
    testBundle();

    if (g_failures == 0) {
        std::printf("test_scroll_of_magic_mapping: all %d checks passed\n",
                    g_checks);
        return 0;
    }
    std::fprintf(stderr,
                 "test_scroll_of_magic_mapping: %d of %d checks FAILED\n",
                 g_failures, g_checks);
    return 1;
}
