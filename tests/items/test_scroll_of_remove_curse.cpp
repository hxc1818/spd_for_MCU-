// Unit tests for items.scrolls.ScrollOfRemoveCurse
// (src/game/.../items/scrolls/ScrollOfRemoveCurse.{h,cpp}).
//
// WHAT THIS PINS:
//  1. Identity: the JVM binary name, registry resolution/newInstance, and the
//     isInstanceOf chain ScrollOfRemoveCurse -> InventoryScroll -> Scroll ->
//     Item. InventoryScroll is a real C++ base in this tree, so the class
//     derives from it like Java.
//  2. Messages: the full superclass chain and the real text of the scroll's
//     own keys (name/desc/cleansed/not_cleansed/spirit/inv_title), plus the
//     InventoryScroll warning inherited through the chain.
//  3. The Java initializer (bones stays false) and Scroll's inherited
//     stackable/READ action.
//  4. usableOnItem()/uncursable(): equipable and wand items that are unknown
//     or cursed, weapons with a curse enchantment, armor with a curse glyph;
//     plain items are never selectable.
//  5. uncurse(): cursedKnown is always revealed, cursed is cleared, weapon
//     enchantments and armor glyphs are removed, wands refresh their level,
//     and the return value reports whether anything was cleansed. The hero
//     block's updateHT(false) runs with no ring equipped.
//  6. doRead(): reading an unidentified scroll identifies it, detaches it from
//     the backpack and opens the InventoryScroll selector; onSelect(item)
//     dispatches to onItemSelected(), which cleanses exactly the picked item
//     (Java applies the scroll to one item, not to the whole belongings).
//  7. value(): 30 * quantity once known, Scroll's price otherwise.
//  8. The Bundle round trip: Item's key set/order and registry restore.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <initializer_list>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClothArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfRemoveCurse.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/generated_wands.generated.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Dagger.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace items = spdn::items;
namespace scrolls = items::scrolls;
namespace weapon = items::weapon;
namespace armor = items::armor;
namespace wands = items::wands;
namespace hero_ns = spdn::actors::hero;
namespace messages = spdn::messages;

const char* const kName =
    "com.shatteredpixel.shatteredpixeldungeon.items.scrolls."
    "ScrollOfRemoveCurse";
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

// A concrete curse enchantment: the enchantment content family is unported,
// but the base class is complete, so a test double can exist.
class TestCurseEnchantment final : public weapon::Weapon::Enchantment {
public:
    const char* javaClassName() const override {
        return "com.test.TestCurseEnchantment";
    }
    int proc(weapon::Weapon& w, spdn::actors::Char& attacker,
             spdn::actors::Char& defender, int damage) override {
        (void)w;
        (void)attacker;
        (void)defender;
        return damage;
    }
    bool curse() override { return true; }
};

class TestCurseGlyph final : public armor::Armor::Glyph {
public:
    const char* javaClassName() const override {
        return "com.test.TestCurseGlyph";
    }
    int proc(armor::Armor& a, spdn::actors::Char& attacker,
             spdn::actors::Char& defender, int damage) override {
        (void)a;
        (void)attacker;
        (void)defender;
        return damage;
    }
    bool curse() override { return true; }
};

// Installed as InventoryScroll's selector hook; onSelect() is then driven by
// the test, exactly like a WndBag click would.
scrolls::InventoryScroll* g_selector = nullptr;

void captureSelector(scrolls::InventoryScroll& selector) {
    g_selector = &selector;
}

// ---------------------------------------------------------------------------
// Identity and the Messages chain
// ---------------------------------------------------------------------------
void testIdentity() {
    scrolls::ScrollOfRemoveCurse scroll;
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
        check(std::string(c->name) == kName, "chain: ScrollOfRemoveCurse");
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
    // ScrollOfRemoveCurse and warning only on the Java-only InventoryScroll
    // base.
    checkStr(messages::Messages::get(scroll.messageClass(), "inv_title"),
             "Cleanse an item", "Messages: ScrollOfRemoveCurse.inv_title");
    checkStr(messages::Messages::get(scroll.messageClass(), "warning"),
             "Do you really want to cancel this scroll usage? The scroll "
             "wasn't previously identified, so it will be consumed anyway.",
             "Messages: InventoryScroll.warning via the chain");

    check(spd::findClass(kName) != nullptr,
          "registry resolves ScrollOfRemoveCurse");
    spd::Bundlable* const raw = spd::newInstance(kName);
    check(raw != nullptr, "newInstance(ScrollOfRemoveCurse)");
    if (raw != nullptr) {
        const spd::Ref<scrolls::ScrollOfRemoveCurse> made(
            static_cast<scrolls::ScrollOfRemoveCurse*>(raw));
        checkStr(spd::String(made->javaClassName()), kName,
                 "newInstance class");
    }
}

// ---------------------------------------------------------------------------
// Fields, actions, unknown text
// ---------------------------------------------------------------------------
void testFieldsAndUnknownText() {
    scrolls::ScrollOfRemoveCurse scroll;

    check(scroll.stackable, "stackable (Scroll)");
    check(!scroll.bones, "bones stays false (unlike ScrollOfIdentify)");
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

    // Still unknown: value() takes Scroll's fallback branch.
    scroll.quantity(2);
    checkEq(scroll.value(), 60, "unknown value = Scroll's 30*quantity");
    checkEq(scroll.energyVal(), 12, "energyVal = 6*quantity");
}

// ---------------------------------------------------------------------------
// Known text and price
// ---------------------------------------------------------------------------
void testKnownTextAndValue() {
    scrolls::ScrollOfRemoveCurse scroll;
    scroll.quantity(2);

    scroll.identify(true);
    check(scroll.isKnown(), "identify() makes the class known");
    check(scroll.isIdentified(), "isIdentified follows isKnown");
    checkStr(scroll.name(), "scroll of remove curse", "known name");
    const spd::String knownDesc = scroll.desc();
    checkStr(knownDesc,
             "The incantation on this scroll will instantly strip any curses "
             "from a single weapon, ring, wand, armor, or artifact.",
             "known desc");
    checkStr(scroll.info(), knownDesc.c_str(), "known info is desc");
    checkEq(scroll.value(), 60, "known value = 30*quantity");
    checkEq(scroll.energyVal(), 12, "energyVal = 6*quantity");

    checkStr(messages::Messages::get(scroll.messageClass(), "cleansed"),
             "Your item glows with a cleansing light, and a malevolent "
             "energy disperses!",
             "Messages: cleansed");
    checkStr(messages::Messages::get(scroll.messageClass(), "not_cleansed"),
             "Your item glows with a cleansing light, but nothing happens.",
             "Messages: not_cleansed");
    checkStr(messages::Messages::get(scroll.messageClass(), "spirit"),
             "Your scroll frees the tormented spirit!", "Messages: spirit");
}

// ---------------------------------------------------------------------------
// usableOnItem / uncursable / uncurse
// ---------------------------------------------------------------------------
void testUncurseItems() {
    scrolls::ScrollOfRemoveCurse scroll;

    // A plain Item is never selectable, but uncurse() still reveals it.
    items::Item plain;
    check(!scroll.usableOnItem(plain), "plain item not selectable");
    check(!scrolls::ScrollOfRemoveCurse::uncursable(plain),
          "plain item not uncursable");
    check(!scrolls::ScrollOfRemoveCurse::uncurse(nullptr, plain),
          "uncursed plain item does not proc");
    check(plain.cursedKnown, "uncurse reveals cursedKnown");
    plain.cursed = true;
    check(scrolls::ScrollOfRemoveCurse::uncurse(nullptr, plain),
          "cursed plain item procs");
    check(!plain.cursed, "plain item is no longer cursed");

    // EquipableItem: unknown or cursed is selectable.
    items::weapon::melee::Dagger dagger;
    check(!dagger.isIdentified(), "dagger starts unidentified");
    check(scroll.usableOnItem(dagger), "unidentified dagger is selectable");
    check(!scrolls::ScrollOfRemoveCurse::uncurse(nullptr, dagger),
          "revealing an uncursed dagger does not proc");
    check(dagger.cursedKnown, "dagger cursedKnown revealed");
    dagger.levelKnown = true;
    check(!scroll.usableOnItem(dagger),
          "identified uncursed dagger is not selectable");
    dagger.cursed = true;
    check(scroll.usableOnItem(dagger), "cursed dagger is selectable");
    check(scrolls::ScrollOfRemoveCurse::uncurse(nullptr, dagger),
          "cursed dagger procs");
    check(!dagger.cursed, "dagger curse removed");
    check(!scroll.usableOnItem(dagger), "cleansed dagger is not selectable");

    // Armor: the same rule through Armor's isIdentified.
    armor::ClothArmor cloth;
    check(scroll.usableOnItem(cloth), "unidentified armor is selectable");
    cloth.levelKnown = true;
    cloth.cursedKnown = true;
    cloth.cursed = true;
    check(scroll.usableOnItem(cloth), "cursed armor is selectable");
    check(scrolls::ScrollOfRemoveCurse::uncurse(nullptr, cloth),
          "cursed armor procs");
    check(!cloth.cursed, "armor curse removed");

    // Wand: selectable while unknown, and uncurse() refreshes its level.
    wands::WandOfCorrosion wand;
    check(scroll.usableOnItem(wand), "unidentified wand is selectable");
    wand.maxCharges = 0;
    check(!scrolls::ScrollOfRemoveCurse::uncurse(nullptr, wand),
          "uncursed wand does not proc");
    checkEq(wand.maxCharges, 2, "uncurse refreshes the wand (2 + level 0)");
    wand.cursed = true;
    check(scrolls::ScrollOfRemoveCurse::uncurse(nullptr, wand),
          "cursed wand procs");
    check(!wand.cursed, "wand curse removed");

    // The varargs form reports whether ANY item procced.
    items::weapon::melee::Dagger first;
    items::weapon::melee::Dagger second;
    second.cursed = true;
    check(scrolls::ScrollOfRemoveCurse::uncurse(nullptr, {&first, &second}),
          "multi-item uncurse procs on the cursed one");
    check(!second.cursed, "multi-item uncurse cleansed the cursed one");
    check(!scrolls::ScrollOfRemoveCurse::uncurse(nullptr, {&first, nullptr}),
          "multi-item uncurse with nothing cursed does not proc");
    check(first.cursedKnown && second.cursedKnown,
          "multi-item uncurse reveals every non-null item");
}

// ---------------------------------------------------------------------------
// Weapon enchantment / armor glyph removal
// ---------------------------------------------------------------------------
void testCurseEnchantmentAndGlyph() {
    items::weapon::melee::Dagger dagger;
    dagger.levelKnown = true;
    dagger.cursedKnown = true;
    dagger.enchantment = spd::makeRef<TestCurseEnchantment>();

    check(dagger.hasCurseEnchant(), "dagger has a curse enchantment");
    check(scrolls::ScrollOfRemoveCurse::uncursable(dagger),
          "curse-enchanted dagger is uncursable");
    check(scrolls::ScrollOfRemoveCurse::uncurse(nullptr, dagger),
          "curse enchantment removal procs");
    check(dagger.enchantment == nullptr, "enchantment removed");

    armor::ClothArmor cloth;
    cloth.levelKnown = true;
    cloth.cursedKnown = true;
    cloth.glyph = spd::makeRef<TestCurseGlyph>();

    check(cloth.hasCurseGlyph(), "armor has a curse glyph");
    check(scrolls::ScrollOfRemoveCurse::uncursable(cloth),
          "curse-glyphed armor is uncursable");
    check(scrolls::ScrollOfRemoveCurse::uncurse(nullptr, cloth),
          "curse glyph removal procs");
    check(cloth.glyph == nullptr, "glyph removed");
}

// ---------------------------------------------------------------------------
// Hero: the equipped-slot check and doRead's real selector path
// ---------------------------------------------------------------------------
void testHeroAndDoRead() {
    // uncursable() evaluates the Degrade check before isEquipped(); with no
    // Degrade stand-in attached the loud isEquipped() stub is never reached.
    {
        const spd::Ref<hero_ns::Hero> hero = spd::makeRef<hero_ns::Hero>();
        spdn::Dungeon::hero = hero;
        items::weapon::melee::Dagger dagger;
        dagger.levelKnown = true;
        dagger.cursedKnown = true;
        check(!scrolls::ScrollOfRemoveCurse::uncursable(dagger),
              "no-Degrade hero does not reach the isEquipped stub");
        spdn::Dungeon::hero = nullptr;
    }

    // uncurse(hero, item) runs the hero block: updateHT(false) with no ring.
    {
        hero_ns::Hero hero;
        hero.lvl = 3;
        items::weapon::melee::Dagger dagger;
        dagger.cursed = true;
        check(scrolls::ScrollOfRemoveCurse::uncurse(&hero, dagger),
              "hero uncurse procs");
        checkEq(hero.HT, 30, "updateHT: 20 + 5*(lvl-1)");
        check(!dagger.cursed, "hero uncurse removed the curse");
    }

    // doRead(): the real InventoryScroll path -- identify, detach from the
    // backpack and open the selector; onSelect(item) dispatches to
    // onItemSelected() for the one picked item.
    {
        hero_ns::Hero hero;
        const spd::Ref<scrolls::ScrollOfRemoveCurse> scroll =
            spd::makeRef<scrolls::ScrollOfRemoveCurse>();
        hero.belongings.backpack.items.add(scroll);

        const auto dagger = spd::makeRef<items::weapon::melee::Dagger>();
        dagger->cursed = true;
        dagger->levelKnown = true;
        dagger->cursedKnown = true;
        const auto cloth = spd::makeRef<armor::ClothArmor>();
        cloth->cursed = true;
        cloth->levelKnown = true;
        cloth->cursedKnown = true;
        hero.belongings.weapon_ = dagger;
        hero.belongings.armor_ = cloth;

        g_selector = nullptr;
        scrolls::InventoryScroll::setSelectItemHookForTest(&captureSelector);
        scroll->execute(&hero, scroll->defaultAction());  // READ -> doRead()

        check(scroll->isKnown(), "doRead identifies the scroll");
        check(!hero.belongings.backpack.contains(scroll.get()),
              "doRead detaches the scroll from the backpack");
        check(g_selector != nullptr, "doRead opens the item selector");

        if (g_selector != nullptr) {
            g_selector->onSelect(dagger.get());
        }
        check(!dagger->cursed,
              "the selector cleanses the picked equipped weapon");
        check(cloth->cursed,
              "an unpicked item is untouched (Java applies to one item)");

        scrolls::InventoryScroll::setSelectItemHookForTest(nullptr);
        g_selector = nullptr;

        // Clear the static curUser borrow before the stack hero dies.
        scroll->setCurrent(nullptr);
    }
}

// ---------------------------------------------------------------------------
// Save format
// ---------------------------------------------------------------------------
void testBundle() {
    scrolls::ScrollOfRemoveCurse scroll;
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
        const spd::Ref<scrolls::ScrollOfRemoveCurse> restored(
            static_cast<scrolls::ScrollOfRemoveCurse*>(raw));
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
    // (Scroll's ItemStatusHandler seam), exactly like Java. doRead() then runs
    // while the class is still unknown, so its identify branch is exercised.
    testFieldsAndUnknownText();
    testHeroAndDoRead();
    testIdentity();
    testKnownTextAndValue();
    testUncurseItems();
    testCurseEnchantmentAndGlyph();
    testBundle();

    if (g_failures == 0) {
        std::printf("test_scroll_of_remove_curse: all %d checks passed\n",
                    g_checks);
        return 0;
    }
    std::fprintf(stderr,
                 "test_scroll_of_remove_curse: %d of %d checks FAILED\n",
                 g_failures, g_checks);
    return 1;
}
