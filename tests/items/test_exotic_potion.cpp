// Unit tests for items.potions.exotic.ExoticPotion
// (src/game/.../items/potions/exotic/ExoticPotion.{h,cpp}).
//
// WHAT THIS PINS:
//  1. Identity: the JVM binary name, registry resolution/newInstance, the
//     isInstanceOf chain ExoticPotion -> Potion -> Item, and the Messages chain
//     ExoticPotion -> Potion -> Item -> Object.
//  2. The two class maps (:50-89): all 12 Java pairs, exact inversion in both
//     directions, Java's insertion order, and no entry for the base class.
//  3. The inherited Potion data (stackable, DRINK, not upgradable), the
//     unknown colour text resolved through the ExoticPotion chain, and actions.
//  4. The mapping seam through a test-only exotic: isKnown()/setKnown() read
//     and write the REGULAR potion's class-level known state, and
//     value()/energyVal() add Java's +20 gold / +4 energy.
//  5. The Bundle round trip: Item's key set/order and registry restore.
//  6. The loud refusals, in a re-executed child (see the fatal section): the
//     base class has no exoToReg entry, so isKnown()/value() never invent one.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfPurity.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/exotic/ExoticPotion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Dagger.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace potions = spdn::items::potions;
namespace exotic = potions::exotic;

const char* const kName =
    "com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.ExoticPotion";
const char* const kPotion =
    "com.shatteredpixel.shatteredpixeldungeon.items.potions.Potion";
const char* const kItem =
    "com.shatteredpixel.shatteredpixeldungeon.items.Item";
const char* const kDagger =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Dagger";

const char* const kStrength =
    "com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfStrength";
const char* const kMastery =
    "com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.PotionOfMastery";
const char* const kPurity =
    "com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfPurity";
const char* const kCleansing =
    "com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.PotionOfCleansing";

// items.properties, verbatim from the baked English data. ExoticPotion has its
// own colour/unknown_desc entries (items.potions.exotic.exoticpotion.*), so
// these are NOT Potion's "crimson potion" / "swirling colorful liquid" text.
const char* const kUnknownName = "exotic crimson potion";
const char* const kUnknownDesc =
    "This round flask contains a grainy colorful liquid. It seems to be "
    "foreign to this land, who knows what it might do when drunk or thrown?";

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

// Test-only exotic: ExoticPotion keys everything off getClass()/javaClassName(),
// so this exercises the mapping logic without porting PotionOfCleansing.
class CleansingProbe : public exotic::ExoticPotion {
public:
    const char* javaClassName() const override { return kCleansing; }
    bool isInstanceOf(const char* name) const override {
        return std::strcmp(name, kCleansing) == 0 ||
               exotic::ExoticPotion::isInstanceOf(name);
    }
};

// ---------------------------------------------------------------------------
// Identity and the Messages chain
// ---------------------------------------------------------------------------
void testIdentity() {
    exotic::ExoticPotion p;
    checkStr(spd::String(p.javaClassName()), kName, "javaClassName");

    check(p.isInstanceOf(kName), "isInstanceOf itself");
    check(p.isInstanceOf(kPotion), "isInstanceOf Potion");
    check(p.isInstanceOf(kItem), "isInstanceOf Item");
    check(!p.isInstanceOf(kDagger), "not a Dagger");

    const spdn::messages::MessageClass* c = p.messageClass();
    check(c != nullptr, "messageClass non-null");
    if (c != nullptr) {
        check(std::string(c->name) == kName, "chain: ExoticPotion");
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

    // The chain is functional: unknown_desc is ExoticPotion's own entry, while
    // ac_drink lives only on Potion and is reached through the superclass link.
    checkStr(spdn::messages::Messages::get(p.messageClass(), "unknown_desc"),
             kUnknownDesc, "Messages: ExoticPotion.unknown_desc");
    checkStr(spdn::messages::Messages::get(p.messageClass(), "ac_drink"),
             "DRINK", "Messages: Potion.ac_drink via the chain");

    check(spd::findClass(kName) != nullptr, "registry resolves ExoticPotion");
    spd::Bundlable* const raw = spd::newInstance(kName);
    check(raw != nullptr, "newInstance(ExoticPotion)");
    if (raw != nullptr) {
        const spd::Ref<exotic::ExoticPotion> made(
            static_cast<exotic::ExoticPotion*>(raw));
        checkStr(spd::String(made->javaClassName()), kName,
                 "newInstance class");
    }
}

// ---------------------------------------------------------------------------
// regToExo / exoToReg
// ---------------------------------------------------------------------------
void testMaps() {
    const spd::LinkedHashMap<std::string, std::string>& regToExo =
        exotic::ExoticPotion::regToExo();
    const spd::LinkedHashMap<std::string, std::string>& exoToReg =
        exotic::ExoticPotion::exoToReg();

    checkEq(regToExo.size(), 12, "regToExo has Java's 12 pairs");
    checkEq(exoToReg.size(), 12, "exoToReg has Java's 12 pairs");

    // LinkedHashMap keeps insertion order: Java's static block starts with
    // Strength -> Mastery (:53-54).
    check(!regToExo.entries().empty() &&
              regToExo.entries().front().key == kStrength &&
              regToExo.entries().front().value == kMastery,
          "regToExo first entry is Strength -> Mastery");
    check(!exoToReg.entries().empty() &&
              exoToReg.entries().front().key == kMastery &&
              exoToReg.entries().front().value == kStrength,
          "exoToReg first entry is Mastery -> Strength");

    const std::string* const mastery = regToExo.find(kStrength);
    check(mastery != nullptr && *mastery == kMastery,
          "regToExo: Strength -> Mastery");
    const std::string* const strength = exoToReg.find(kMastery);
    check(strength != nullptr && *strength == kStrength,
          "exoToReg: Mastery -> Strength");
    const std::string* const cleansing = regToExo.find(kPurity);
    check(cleansing != nullptr && *cleansing == kCleansing,
          "regToExo: Purity -> Cleansing");

    // Exact bijection, both directions, every pair.
    for (const auto& entry : regToExo) {
        const std::string* const back = exoToReg.find(entry.value);
        check(back != nullptr && *back == entry.key,
              "exoToReg is the inverse of regToExo");
    }
    for (const auto& entry : exoToReg) {
        const std::string* const there = regToExo.find(entry.value);
        check(there != nullptr && *there == entry.key,
              "regToExo is the inverse of exoToReg");
    }

    // Java: exoToReg.get(ExoticPotion.class) is null for the base class.
    check(!exoToReg.containsKey(kName),
          "the base ExoticPotion has no regular counterpart");
}

// ---------------------------------------------------------------------------
// Inherited Potion data and unknown text
// ---------------------------------------------------------------------------
void testInheritedFields() {
    potions::PotionOfPurity anchor;
    (void)anchor;
    CleansingProbe p;

    check(p.stackable, "stackable (Potion)");
    check(!p.bones, "bones stays false");
    check(!p.unique, "not unique");
    check(!p.isUpgradable(), "not upgradable (Potion)");
    checkStr(p.defaultAction(), "DRINK", "unknown default action is DRINK");

    const spd::ArrayList<spd::String> actions = p.actions(nullptr);
    checkEq(actions.size(), 3, "actions: DROP, THROW, DRINK");
    if (actions.size() == 3) {
        checkStr(actions.get(0), "DROP", "action 0");
        checkStr(actions.get(1), "THROW", "action 1");
        checkStr(actions.get(2), "DRINK", "action 2");
    }

    // Potion's handler==null branch: colour text, resolved through the
    // ExoticPotion message chain.
    checkStr(p.name(), kUnknownName, "unknown name is the colour text");
    checkStr(p.desc(), kUnknownDesc, "unknown desc (Potion)");
    checkStr(p.info(), kUnknownDesc, "unknown info is desc");
}

// ---------------------------------------------------------------------------
// The mapping seam: regular potion known state + Java's price bonuses
// ---------------------------------------------------------------------------
void testMappingProbe() {
    // Force PotionOfPurity's TU into this test binary: the registry can only
    // find a hand-registered class whose object file is linked.
    potions::PotionOfPurity anchor;
    (void)anchor;

    CleansingProbe probe;
    probe.quantity(2);

    check(!probe.isKnown(),
          "probe starts unknown: the regular potion is unknown");
    checkEq(probe.value(), 100, "unknown value: (Potion 30 + 20) * 2");
    checkEq(probe.energyVal(), 20, "unknown energy: (Potion 6 + 4) * 2");

    probe.setKnown();
    check(probe.isKnown(), "setKnown marks the REGULAR class known");
    checkEq(probe.value(), 120, "known value: (Purity 40 + 20) * 2");
    checkEq(probe.energyVal(), 20, "energyVal stays (Potion 6 + 4) * 2");
}

// ---------------------------------------------------------------------------
// Save format
// ---------------------------------------------------------------------------
void testBundle() {
    exotic::ExoticPotion p;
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
        const spd::Ref<exotic::ExoticPotion> restored(
            static_cast<exotic::ExoticPotion*>(raw));
        checkStr(spd::String(restored->javaClassName()), kName,
                 "restored class");
        checkEq(restored->quantity(), 3, "restored quantity");
        checkEq(restored->level(), 2, "restored level");
        check(restored->levelKnown, "restored levelKnown");
        check(restored->cursed, "restored cursed");
        check(restored->cursedKnown, "restored cursedKnown");
    }
}

// ---------------------------------------------------------------------------
// -- the cases: each one MUST abort ------------------------------------------
//
// spd::throwJavaException() logs and aborts the process; there is no catching
// it. The base ExoticPotion has no exoToReg entry (Java would pass a null
// Class), and the port refuses instead of guessing a regular potion. A test
// that the abort HAPPENS must run in a child process.
// ---------------------------------------------------------------------------

void caseBaseIsKnown() {
    exotic::ExoticPotion p;
    p.isKnown();  // no exoToReg entry for ExoticPotion itself
}

void caseBaseValue() {
    exotic::ExoticPotion p;
    p.value();  // same lookup, through Reflection.newInstance's stand-in
}

struct Case {
    const char* name;
    void (*fn)();
};

const Case kCases[] = {
    {"base-isKnown-no-mapping", caseBaseIsKnown},
    {"base-value-no-mapping", caseBaseValue},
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

// std::system's return value is the raw wait status on POSIX and the exit code
// on Windows; normalize so "the child exited 42" is detected on both.
int exitCodeOf(int status) {
#if defined(_WIN32)
    return status;
#else
    if (status == -1) return -1;
    if (WIFEXITED(status)) return WEXITSTATUS(status);
    if (WIFSIGNALED(status)) return 128 + WTERMSIG(status);
    return status;
#endif
}

int runChild(const char* name) {
    for (const Case& c : kCases) {
        if (std::string(c.name) == name) {
            std::fprintf(stderr, "fatal-case %s: entering\n", name);
            c.fn();
            // Reaching this means the "fatal" call was not fatal.
            std::fprintf(stderr, "fatal-case %s: SURVIVED, expected abort\n",
                         name);
            return kSurvived;
        }
    }
    std::fprintf(stderr, "fatal-case: no such case '%s'\n", name);
    return kBadCase;
}

int runParent(const std::string& exe) {
    int failures = 0;
    for (const Case& c : kCases) {
        // Quote the exe path: the build dir may contain spaces.
        const std::string cmd = "\"" + exe + "\" " + c.name;
        const int rc = exitCodeOf(std::system(cmd.c_str()));
        const bool died = rc != 0 && rc != kSurvived && rc != kBadCase;
        std::printf("  %-22s -> child exit %d (%s)\n", c.name, rc,
                    died ? "aborted as expected" : "DID NOT ABORT");
        if (!died) ++failures;
    }
    return failures == 0 ? 0 : 1;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc > 1) return runChild(argv[1]);

    testIdentity();
    testMaps();
    testInheritedFields();
    testBundle();
    // Last: marking the regular potion known is global state, like Java.
    testMappingProbe();

    const std::string exe = selfExePath();
    if (exe.empty()) {
        std::fprintf(stderr, "FAIL: cannot locate this binary for re-exec\n");
        return 1;
    }
    const int fatalFailures = runParent(exe);

    if (g_failures == 0 && fatalFailures == 0) {
        std::printf("test_exotic_potion: all %d checks passed\n", g_checks);
        return 0;
    }
    std::fprintf(stderr,
                 "test_exotic_potion: %d of %d checks FAILED (%d fatal cases "
                 "failed)\n",
                 g_failures, g_checks, fatalFailures);
    return 1;
}
