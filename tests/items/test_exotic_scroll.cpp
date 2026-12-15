// Unit tests for items.scrolls.exotic.ExoticScroll
// (src/game/.../items/scrolls/exotic/ExoticScroll.{h,cpp}).
//
// WHAT THIS PINS:
//  1. Identity: the JVM binary name, registry resolution/newInstance, and the
//     isInstanceOf chain ExoticScroll -> Scroll -> Item, plus the Messages
//     chain ending at java.lang.Object.
//  2. The two maps: Java's 12 regular<->exotic pairs, in Java's insertion
//     order (LinkedHashMap), both directions, and that every name is the real
//     JVM binary name (the generated registry knows it).
//  3. Lookup: exoticFor()/regularFor() return the mapped name, and nullptr
//     (Java's null) for anything else, including a null key.
//  4. isKnown()/setKnown(): the exotic class follows its REGULAR counterpart's
//     class-level known state, setKnown() marks the regular class, and a new
//     exotic instance sees it. value()/energyVal() delegate to the regular
//     instance (+30 / +6) times quantity.
//  5. anonymous short-circuits isKnown() before the counterpart is needed.
//  6. The Bundle round trip: ExoticScroll adds no keys; the registry restores
//     the class from __className.
//  7. Fatal paths (subprocess, like tests/levelgen/test_levelgen_fatal.cpp):
//     a counterpart with no C++ port aborts instead of returning wrong data,
//     and an exotic class with no mapping aborts.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfIdentify.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfMagicMapping.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfMirrorImage.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfRemoveCurse.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfUpgrade.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ExoticScroll.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/generated_exotic_scrolls.generated.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/generated_scrolls.generated.h"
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
namespace scrolls = spdn::items::scrolls;
namespace exotic = scrolls::exotic;

const char* const kExoticScroll =
    "com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic.ExoticScroll";
const char* const kScroll =
    "com.shatteredpixel.shatteredpixeldungeon.items.scrolls.Scroll";
const char* const kItem =
    "com.shatteredpixel.shatteredpixeldungeon.items.Item";

const char* const kUpgrade =
    "com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfUpgrade";
const char* const kEnchantment =
    "com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic.ScrollOfEnchantment";
const char* const kIdentify =
    "com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfIdentify";
const char* const kDivination =
    "com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic.ScrollOfDivination";
const char* const kTeleportation =
    "com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfTeleportation";
const char* const kPassage =
    "com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic.ScrollOfPassage";
const char* const kMysticalEnergy =
    "com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic.ScrollOfMysticalEnergy";

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const std::string& what) {
    ++g_checks;
    if (!ok) {
        std::fprintf(stderr, "FAIL: %s\n", what.c_str());
        ++g_failures;
    }
}

void checkEq(long long got, long long want, const std::string& what) {
    ++g_checks;
    if (got != want) {
        std::fprintf(stderr, "FAIL: %s (got %lld, want %lld)\n", what.c_str(),
                     got, want);
        ++g_failures;
    }
}

void checkStr(const spd::String& got, const char* want,
              const std::string& what) {
    ++g_checks;
    if (!got.equals(want)) {
        std::fprintf(stderr, "FAIL: %s\n  got  \"%s\"\n  want \"%s\"\n",
                     what.c_str(), got.c_str(), want);
        ++g_failures;
    }
}

// A concrete exotic scroll whose class identity the test chooses. This is how
// a Java concrete subclass (all still unported) looks to the base class.
class TestExoticScroll : public exotic::ExoticScroll {
public:
    explicit TestExoticScroll(const char* name) : name_(name) {}
    const char* javaClassName() const override { return name_; }

private:
    const char* name_;
};

// Java's static block (:50-84), in order.
struct Pair {
    const char* regular;
    const char* exotic;
};

const Pair kPairs[] = {
    {kUpgrade, kEnchantment},
    {kIdentify, kDivination},
    {"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfRemoveCurse",
     "com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic.ScrollOfAntiMagic"},
    {"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfMirrorImage",
     "com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic.ScrollOfPrismaticImage"},
    {"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfRecharging",
     "com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic.ScrollOfMysticalEnergy"},
    {kTeleportation, kPassage},
    {"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfLullaby",
     "com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic.ScrollOfSirensSong"},
    {"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfMagicMapping",
     "com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic.ScrollOfForesight"},
    {"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfRage",
     "com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic.ScrollOfChallenge"},
    {"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfRetribution",
     "com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic.ScrollOfPsionicBlast"},
    {"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfTerror",
     "com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic.ScrollOfDread"},
    {"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfTransmutation",
     "com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic.ScrollOfMetamorphosis"},
};

const int kPairCount = static_cast<int>(sizeof(kPairs) / sizeof(kPairs[0]));

// ---------------------------------------------------------------------------
// Identity and the Messages chain
// ---------------------------------------------------------------------------
void testIdentity() {
    exotic::ExoticScroll scroll;
    checkStr(spd::String(scroll.javaClassName()), kExoticScroll,
             "javaClassName");

    check(scroll.isInstanceOf(kExoticScroll), "isInstanceOf itself");
    check(scroll.isInstanceOf(kScroll), "isInstanceOf Scroll");
    check(scroll.isInstanceOf(kItem), "isInstanceOf Item");
    check(!scroll.isInstanceOf(kUpgrade), "not a ScrollOfUpgrade");

    const spdn::messages::MessageClass* c = scroll.messageClass();
    check(c != nullptr, "messageClass non-null");
    if (c != nullptr) {
        check(std::string(c->name) == kExoticScroll, "chain: ExoticScroll");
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

    // ExoticScroll has its own unknown_desc in items.properties (the black
    // parchment text); the Scroll superclass text is only the fallback.
    checkStr(
        spdn::messages::Messages::get(scroll.messageClass(), "unknown_desc"),
        "A glowing indecipherable magical rune is written on this black "
        "parchment. It seems to be foreign to this land, who knows what it "
        "will do when read aloud?",
        "Messages: ExoticScroll's own unknown_desc");

    check(spd::findClass(kExoticScroll) != nullptr,
          "registry resolves ExoticScroll");
    spd::Bundlable* const raw = spd::newInstance(kExoticScroll);
    check(raw != nullptr, "newInstance(ExoticScroll)");
    if (raw != nullptr) {
        const spd::Ref<exotic::ExoticScroll> made(
            static_cast<exotic::ExoticScroll*>(raw));
        checkStr(spd::String(made->javaClassName()), kExoticScroll,
                 "newInstance class");
    }
}

// ---------------------------------------------------------------------------
// The two maps
// ---------------------------------------------------------------------------
void testMaps() {
    const exotic::ExoticScroll::ClassMap& regToExo =
        exotic::ExoticScroll::regToExo();
    const exotic::ExoticScroll::ClassMap& exoToReg =
        exotic::ExoticScroll::exoToReg();

    checkEq(regToExo.size(), kPairCount, "regToExo size");
    checkEq(exoToReg.size(), kPairCount, "exoToReg size");

    // Insertion order and both directions, entry by entry.
    const std::vector<exotic::ExoticScroll::ClassMap::Entry>& regEntries =
        regToExo.entries();
    const std::vector<exotic::ExoticScroll::ClassMap::Entry>& exoEntries =
        exoToReg.entries();
    checkEq(static_cast<long long>(regEntries.size()), kPairCount,
            "regToExo entry count");
    checkEq(static_cast<long long>(exoEntries.size()), kPairCount,
            "exoToReg entry count");
    for (int i = 0; i < kPairCount; ++i) {
        const std::string ctx = std::string("pair ") + std::to_string(i);
        if (i < static_cast<int>(regEntries.size())) {
            check(regEntries[i].key == kPairs[i].regular,
                  ctx + ": regToExo key order");
            check(regEntries[i].value == kPairs[i].exotic,
                  ctx + ": regToExo value");
        }
        if (i < static_cast<int>(exoEntries.size())) {
            check(exoEntries[i].key == kPairs[i].exotic,
                  ctx + ": exoToReg key order");
            check(exoEntries[i].value == kPairs[i].regular,
                  ctx + ": exoToReg value");
        }

        // The names are real JVM binary names: the generated registry knows
        // every regular and exotic scroll class.
        check(spd::findClass(kPairs[i].regular) != nullptr,
              ctx + ": regular name is a registry class");
        check(spd::findClass(kPairs[i].exotic) != nullptr,
              ctx + ": exotic name is a registry class");

        // Lookup helpers in both directions.
        const char* const exo = exotic::ExoticScroll::exoticFor(
            kPairs[i].regular);
        check(exo != nullptr && std::string(exo) == kPairs[i].exotic,
              ctx + ": exoticFor");

        const char* const reg = exotic::ExoticScroll::regularFor(
            kPairs[i].exotic);
        check(reg != nullptr && std::string(reg) == kPairs[i].regular,
              ctx + ": regularFor");
    }

    check(exotic::ExoticScroll::exoticFor(kEnchantment) == nullptr,
          "exoticFor: an exotic class is not a regular key");
    check(exotic::ExoticScroll::regularFor(kUpgrade) == nullptr,
          "regularFor: a regular class is not an exotic key");
    check(exotic::ExoticScroll::exoticFor("com.example.Nope") == nullptr,
          "exoticFor: unknown class is null");
    check(exotic::ExoticScroll::regularFor("com.example.Nope") == nullptr,
          "regularFor: unknown class is null");
    check(exotic::ExoticScroll::exoticFor(nullptr) == nullptr,
          "exoticFor(null) is Java's map.get(null) == null");
    check(exotic::ExoticScroll::regularFor(nullptr) == nullptr,
          "regularFor(null) is Java's map.get(null) == null");
}

// ---------------------------------------------------------------------------
// Known state and price
// ---------------------------------------------------------------------------
void testKnownAndValue() {
    // The identification set is class-level and global (Scroll.h), so this
    // runs before anything identifies ScrollOfUpgrade.
    {
        TestExoticScroll enchantment(kEnchantment);
        check(!enchantment.isKnown(), "exotic starts unknown");
        // ScrollOfUpgrade is unknown: 30, +30.
        checkEq(enchantment.value(), 60, "unknown value = (30 + 30) * 1");
        checkEq(enchantment.energyVal(), 12, "energyVal = (6 + 6) * 1");
    }

    {
        TestExoticScroll enchantment(kEnchantment);
        enchantment.setKnown();
        check(enchantment.isKnown(), "setKnown() marks the regular class");
        // ScrollOfUpgrade is known: value 50, energyVal 10 (its own
        // overrides), +30 / +6.
        checkEq(enchantment.value(), 80, "known value = (50 + 30) * 1");
        checkEq(enchantment.energyVal(), 16,
                "known energyVal = (10 + 6) * 1");

        enchantment.quantity(2);
        checkEq(enchantment.value(), 160, "value scales with quantity");
        checkEq(enchantment.energyVal(), 32,
                "energyVal scales with quantity");

        // setKnown() when already known is a no-op (no abort, same state).
        enchantment.setKnown();
        check(enchantment.isKnown(), "still known");
    }

    // The known state is class-level: a fresh instance of the same exotic
    // class sees it, exactly like Java's global handler.
    {
        TestExoticScroll enchantment(kEnchantment);
        check(enchantment.isKnown(), "known state is class-level");
    }

    // The other direction of the map is used too: a different exotic class
    // maps to a different regular class.
    {
        TestExoticScroll divination(kDivination);
        check(!divination.isKnown(), "divination starts unknown");
        // ScrollOfIdentify is unknown: 30, +30.
        checkEq(divination.value(), 60, "divination value");
        divination.setKnown();
        check(divination.isKnown(), "divination known");
    }
}

// ---------------------------------------------------------------------------
// anonymous
// ---------------------------------------------------------------------------
void testAnonymous() {
    // ScrollOfMysticalEnergy's regular counterpart (ScrollOfRecharging) is
    // unported, but an anonymous scroll is known without consulting it.
    TestExoticScroll mysticalEnergy(kMysticalEnergy);
    mysticalEnergy.anonymize();
    check(mysticalEnergy.isKnown(),
          "anonymous is known before the counterpart is needed");
}

// ---------------------------------------------------------------------------
// Save format
// ---------------------------------------------------------------------------
void testBundle() {
    exotic::ExoticScroll scroll;
    scroll.quantity(3);

    spd::Bundle b;
    scroll.storeInBundle(b);
    const std::vector<std::string> want = {
        "quantity", "level", "levelKnown", "cursed", "cursedKnown",
        "kept_lost"};
    check(b.getKeys() == want, "save keys and order are Item's");

    b.putString("__className", kExoticScroll);
    spd::Bundle parent;
    parent.putBundle("it", b);
    spd::Bundlable* const raw = parent.get("it");
    check(raw != nullptr, "Bundle.get restores through the registry");
    if (raw != nullptr) {
        const spd::Ref<exotic::ExoticScroll> restored(
            static_cast<exotic::ExoticScroll*>(raw));
        checkStr(spd::String(restored->javaClassName()), kExoticScroll,
                 "restored class");
        checkEq(restored->quantity(), 3, "restored quantity");
    }
}

// ---------------------------------------------------------------------------
// Fatal paths: a subprocess must abort, like the levelgen fatal cases.
// ---------------------------------------------------------------------------
void caseUnportedCounterpartValue() {
    // ScrollOfMysticalEnergy -> ScrollOfRecharging, which has no C++ port.
    TestExoticScroll mysticalEnergy(kMysticalEnergy);
    (void)mysticalEnergy.value();
}

void caseUnportedCounterpartKnown() {
    TestExoticScroll mysticalEnergy(kMysticalEnergy);
    (void)mysticalEnergy.isKnown();
}

void caseUnmappedExoticKnown() {
    TestExoticScroll base(kExoticScroll);
    (void)base.isKnown();
}

struct Case {
    const char* name;
    void (*fn)();
};

const Case kCases[] = {
    {"unported-counterpart-value", caseUnportedCounterpartValue},
    {"unported-counterpart-known", caseUnportedCounterpartKnown},
    {"unmapped-exotic-known", caseUnmappedExoticKnown},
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

int runParent(const std::string& exe) {
    int failures = 0;
    for (const Case& c : kCases) {
        std::string cmd = "\"" + exe + "\" " + c.name;
        int rc = std::system(cmd.c_str());
        bool died = rc != 0 && rc != kSurvived && rc != kBadCase;
        std::printf("  %-28s -> child exit %d (%s)\n", c.name, rc,
                    died ? "aborted as expected" : "DID NOT ABORT");
        if (!died) ++failures;
    }
    return failures == 0 ? 0 : 1;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc > 1) return runChild(argv[1]);

    // spd_core is a STATIC library: a TU that only registers classes at
    // static-init time is dropped unless something references it. These
    // anchors pull in every ported regular scroll the maps name (the
    // generated TU registers Lullaby/Rage/Retribution/Terror together), plus
    // the generated exotic TU (its 7 mechanical exotics register together);
    // ScrollOfTeleportation is anchored by ExoticScroll.cpp itself, and the
    // rest are stubs in the always-linked generated registry.
    {
        scrolls::ScrollOfUpgrade upgradeAnchor;
        scrolls::ScrollOfIdentify identifyAnchor;
        scrolls::ScrollOfMagicMapping magicMappingAnchor;
        scrolls::ScrollOfMirrorImage mirrorImageAnchor;
        scrolls::ScrollOfRemoveCurse removeCurseAnchor;
        scrolls::ScrollOfLullaby lullabyAnchor;
        exotic::ScrollOfAntiMagic exoticAnchor;
        (void)upgradeAnchor;
        (void)identifyAnchor;
        (void)magicMappingAnchor;
        (void)mirrorImageAnchor;
        (void)removeCurseAnchor;
        (void)lullabyAnchor;
        (void)exoticAnchor;
    }

    testIdentity();
    testMaps();
    testKnownAndValue();
    testAnonymous();
    testBundle();

    const std::string exe = selfExePath();
    if (exe.empty()) {
        std::fprintf(stderr, "FAIL: cannot locate this binary for re-exec\n");
        return 1;
    }
    const int fatalFailures = runParent(exe);

    if (g_failures == 0 && fatalFailures == 0) {
        std::printf("test_exotic_scroll: all %d checks passed\n", g_checks);
        return 0;
    }
    std::fprintf(stderr, "test_exotic_scroll: %d of %d checks FAILED\n",
                 g_failures, g_checks);
    return 1;
}
