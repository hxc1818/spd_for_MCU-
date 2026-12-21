// Unit tests for items.potions.PotionOfPurity
// (src/game/.../items/potions/PotionOfPurity.{h,cpp}).
//
// WHAT THIS PINS:
//  1. The Java initializer's inherited data: stackable (Potion), not bones,
//     not unique, not upgradable; the unknown colour name and description
//     (Potion's handler==null branch) before identification.
//  2. value(): Potion's 30*quantity while unknown, Java's 40*quantity once
//     known; energyVal() stays Potion's 6*quantity.
//  3. Identity: the JVM binary name, registry resolution/newInstance,
//     isInstanceOf PotionOfPurity -> Potion -> Item, and the Messages chain.
//  4. The Messages surface: name/desc plus the two class-only keys
//     "freshness" and "protected" that GLog would print.
//  5. defaultAction(): DRINK while unknown, CHOOSE after identification
//     (Potion.canThrowPots lists PotionOfPurity).
//  6. apply(Hero): identify() runs (levelKnown and cursedKnown flip), and on a
//     Ref-owned hero the BlobImmunity buff is attached through Buff::prolong.
//     GLog and SpellSprite also run (the latter is a no-op headless).
//  7. The Bundle round trip: Item's key set/order and registry restore.
//
// shatter() is covered by tests/items/test_wave57_consumable_tails.cpp, so it
// is not called here.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfPurity.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Dagger.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace potions = spdn::items::potions;

const char* const kName =
    "com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfPurity";
const char* const kPotion =
    "com.shatteredpixel.shatteredpixeldungeon.items.potions.Potion";
const char* const kItem =
    "com.shatteredpixel.shatteredpixeldungeon.items.Item";
const char* const kDagger =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Dagger";

// items.properties, verbatim from the baked English data.
const char* const kUnknownName = "crimson potion";
const char* const kUnknownDesc =
    "This flask contains a swirling colorful liquid. Who knows what it will "
    "do when drunk or thrown?";
const char* const kNameText = "potion of purity";
const char* const kDesc =
    "This magical reagent will quickly neutralize all harmful area-bound "
    "effects in a large area. This includes gasses, fire, arcing electricity, "
    "frost, and gripping plants or webs. Drinking it will envelop you in a "
    "protective film, giving you temporary immunity to such effects.";
const char* const kFreshness = "You feel uncommon freshness in the air.";
const char* const kProtected = "A protective film envelops you!";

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
// Unknown text, inherited fields and the unknown price
// ---------------------------------------------------------------------------
void testUnknownTextAndValue() {
    potions::PotionOfPurity p;
    p.quantity(2);

    check(p.stackable, "stackable (Potion)");
    check(!p.bones, "bones stays false (no initializer)");
    check(!p.unique, "not unique");
    check(!p.isUpgradable(), "not upgradable (Potion)");

    check(!p.isKnown(), "starts unknown");
    checkStr(p.name(), kUnknownName, "unknown name is the colour text");
    checkStr(p.desc(), kUnknownDesc, "unknown desc (Potion)");
    checkStr(p.info(), kUnknownDesc, "unknown info is desc");

    checkEq(p.value(), 60, "unknown value = Potion's 30*quantity");
    checkEq(p.energyVal(), 12, "energyVal = 6*quantity");
    checkStr(p.defaultAction(), "DRINK", "unknown default action is DRINK");
}

// ---------------------------------------------------------------------------
// Identity, registry and the Messages chain
// ---------------------------------------------------------------------------
void testIdentity() {
    potions::PotionOfPurity p;
    checkStr(spd::String(p.javaClassName()), kName, "javaClassName");

    check(p.isInstanceOf(kName), "isInstanceOf itself");
    check(p.isInstanceOf(kPotion), "isInstanceOf Potion");
    check(p.isInstanceOf(kItem), "isInstanceOf Item");
    check(!p.isInstanceOf(kDagger), "not a Dagger");

    const spdn::messages::MessageClass* c = p.messageClass();
    check(c != nullptr, "messageClass non-null");
    if (c != nullptr) {
        check(std::string(c->name) == kName, "chain: PotionOfPurity");
        c = c->superclass;
    }
    check(c != nullptr, "chain: has a superclass");
    if (c != nullptr) {
        check(std::string(c->name) == kPotion, "chain: Potion");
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

    check(spd::findClass(kName) != nullptr,
          "registry resolves PotionOfPurity");
    spd::Bundlable* const raw = spd::newInstance(kName);
    check(raw != nullptr, "newInstance(PotionOfPurity)");
    if (raw != nullptr) {
        const spd::Ref<potions::PotionOfPurity> made(
            static_cast<potions::PotionOfPurity*>(raw));
        checkStr(spd::String(made->javaClassName()), kName,
                 "newInstance class");
    }
}

// ---------------------------------------------------------------------------
// Known text, price and default action
// ---------------------------------------------------------------------------
void testKnownTextValueAndActions() {
    potions::PotionOfPurity p;
    p.quantity(2);
    p.identify(true);

    check(p.isKnown(), "identify() makes the class known");
    check(p.isIdentified(), "isIdentified follows isKnown");
    checkStr(p.name(), kNameText, "known name");
    checkStr(p.desc(), kDesc, "known desc");

    // The class-only keys GLog would print; GLog itself is unported.
    checkStr(spdn::messages::Messages::get(p.messageClass(), "freshness"),
             kFreshness, "Messages: freshness");
    checkStr(spdn::messages::Messages::get(p.messageClass(), "protected"),
             kProtected, "Messages: protected");

    checkEq(p.value(), 80, "known value = 40*quantity");
    checkEq(p.energyVal(), 12, "energyVal stays 6*quantity");
    checkStr(p.defaultAction(), "CHOOSE",
             "can-throw potion defaults to CHOOSE after identify");
}

// ---------------------------------------------------------------------------
// apply(): identify() and the BlobImmunity buff
// ---------------------------------------------------------------------------
void testApplyIdentifies() {
    potions::PotionOfPurity p;
    check(!p.levelKnown, "fresh potion: levelKnown false");
    check(!p.cursedKnown, "fresh potion: cursedKnown false");

    // Buff::prolong takes a Ref<Char>, so the hero must be Ref-owned (a real
    // hero always is; a stack hero gets the documented loud refusal).
    const spd::Ref<spdn::actors::hero::Hero> hero =
        spd::makeRef<spdn::actors::hero::Hero>();
    p.apply(hero.get());

    check(p.levelKnown, "apply(): identify() sets levelKnown");
    check(p.cursedKnown, "apply(): identify() sets cursedKnown");
    check(hero->buff(
              "com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
              "BlobImmunity") != nullptr,
          "apply(): BlobImmunity is attached");
}

// ---------------------------------------------------------------------------
// Save format
// ---------------------------------------------------------------------------
void testBundle() {
    potions::PotionOfPurity p;
    p.quantity(3);
    p.level(2);
    p.levelKnown = true;
    p.cursed = true;
    p.cursedKnown = true;

    spd::Bundle b;
    p.storeInBundle(b);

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
        const spd::Ref<potions::PotionOfPurity> restored(
            static_cast<potions::PotionOfPurity*>(raw));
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
    // Unknown-text and unknown-price checks run first: identifying the class
    // is global state (Potion's ItemStatusHandler seam), exactly like Java.
    testUnknownTextAndValue();
    testIdentity();
    testKnownTextValueAndActions();
    testApplyIdentifies();
    testBundle();

    if (g_failures == 0) {
        std::printf("test_potion_of_purity: all %d checks passed\n", g_checks);
        return 0;
    }
    std::fprintf(stderr, "test_potion_of_purity: %d of %d checks FAILED\n",
                 g_failures, g_checks);
    return 1;
}
