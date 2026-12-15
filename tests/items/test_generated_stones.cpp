// Test for the generated runestones
// (src/game/.../items/stones/generated_stones.generated.h).
//
// WHAT THIS PINS, for every generated stone:
//   * registry resolution by JVM BINARY name -- the exact string a save file
//     stores -- plus newInstance(), javaClassName(), the isInstanceOf chain
//     Runestone -> Item (and InventoryStone for the two use-on-item stones)
//     and the Messages chain name.
//   * the inherited stone data: stackable, always identified, never
//     upgradable, and value()/energyVal() = 15/3 per quantity (StoneOfEnchantment
//     overrides them to 30/5, exactly like its Java body).
//   * defaultAction(): THROW for a plain runestone, USE for an InventoryStone
//     (its initializer replaces Runestone's).
//   * preferredBag: an InventoryStone maps Belongings.Backpack.class onto the
//     registry entry of the same JVM binary name (checked through a probe
//     subclass, the field is protected).
//   * a Bundle round trip on StoneOfFear: the generated class adds no save
//     keys and the registry restores it.
//   * the generated header's class list equals the expected set.
//   * FATAL: every generated guard (activate/onThrow/throwPos/usableOnItem)
//     aborts loudly instead of silently dropping the Java effect. The parent
//     re-executes this binary per case and accepts only a real crash: never a
//     clean exit, the survived/bad-case sentinels, or system()'s -1.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/stones/InventoryStone.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/stones/Runestone.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/stones/generated_stones.generated.h"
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
namespace stones = spdn::items::stones;
namespace items = spdn::items;

const char* const kRunestone =
    "com.shatteredpixel.shatteredpixeldungeon.items.stones.Runestone";
const char* const kInventoryStone =
    "com.shatteredpixel.shatteredpixeldungeon.items.stones.InventoryStone";
const char* const kItem =
    "com.shatteredpixel.shatteredpixeldungeon.items.Item";
const char* const kBackpack =
    "com.shatteredpixel.shatteredpixeldungeon.actors.hero.Belongings$Backpack";
const char* const kPrefix =
    "com.shatteredpixel.shatteredpixeldungeon.items.stones.";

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

std::string readFile(const std::string& path) {
    std::ifstream in(path.c_str(), std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

std::vector<std::string> generatedClassNames() {
    const std::string path = std::string(SPD_SOURCE_DIR) +
        "/src/game/com/shatteredpixel/shatteredpixeldungeon/items/stones/"
        "generated_stones.generated.h";
    std::istringstream in(readFile(path));
    std::vector<std::string> out;
    std::string line;
    const std::string prefix = "class ";
    const std::string marker = " : public ";
    while (std::getline(in, line)) {
        if (line.rfind(prefix, 0) != 0) continue;
        const std::size_t pos = line.find(marker);
        if (pos == std::string::npos) continue;
        out.push_back(line.substr(prefix.size(), pos - prefix.size()));
    }
    return out;
}

// The mechanical subclasses: simple effect stones (guarded activate) plus the
// two InventoryStones whose selector seams are guarded. Aggression,
// Augmentation and Intuition are refused by the converter (non-mechanical
// nested types) and stay unported in the registry.
const char* const kExpected[] = {
    "StoneOfBlast",      "StoneOfBlink",     "StoneOfClairvoyance",
    "StoneOfDeepSleep",  "StoneOfFear",      "StoneOfFlock",
    "StoneOfShock",      "StoneOfDetectMagic", "StoneOfEnchantment",
};

const char* const kInventory[] = {"StoneOfDetectMagic", "StoneOfEnchantment"};

bool isInventory(const std::string& name) {
    for (const char* n : kInventory) {
        if (name == n) return true;
    }
    return false;
}

// preferredBag is protected in InventoryStone; a probe exposes it without
// touching the shared header.
class DetectMagicProbe : public stones::StoneOfDetectMagic {
public:
    const spd::Class* preferredBagClass() const { return preferredBag; }
};

class EnchantmentProbe : public stones::StoneOfEnchantment {
public:
    const spd::Class* preferredBagClass() const { return preferredBag; }
};

void testHeaderSet() {
    const std::vector<std::string> fromHeader = generatedClassNames();
    std::set<std::string> header(fromHeader.begin(), fromHeader.end());
    std::set<std::string> expected;
    for (const char* name : kExpected) expected.insert(name);
    checkEq(static_cast<long long>(header.size()), 9,
            "generated header declares 9 stones");
    check(header == expected,
          "generated header's class set equals the expected set");
}

void testPreferredBag() {
    DetectMagicProbe detect;
    EnchantmentProbe enchant;
    check(detect.preferredBagClass() == spd::findClass(kBackpack),
          "StoneOfDetectMagic: preferredBag is Belongings$Backpack");
    check(enchant.preferredBagClass() == spd::findClass(kBackpack),
          "StoneOfEnchantment: preferredBag is Belongings$Backpack");
    check(spd::findClass(kBackpack) != nullptr,
          "the Backpack class entry exists in the registry");
}

void testOne(const char* name) {
    const std::string binary = std::string(kPrefix) + name;
    const std::string ctx = binary;

    check(spd::findClass(binary.c_str()) != nullptr,
          ctx + ": registry resolves the binary name");
    spd::Bundlable* const raw = spd::newInstance(binary.c_str());
    check(raw != nullptr, ctx + ": newInstance");
    if (raw == nullptr) return;
    const spd::Ref<stones::Runestone> stone(
        static_cast<stones::Runestone*>(raw));

    check(std::string(stone->javaClassName()) == binary, ctx + ": javaClassName");
    check(stone->isInstanceOf(kRunestone), ctx + ": isInstanceOf(Runestone)");
    check(stone->isInstanceOf(kItem), ctx + ": isInstanceOf(Item)");
    check(stone->isInstanceOf(kInventoryStone) == isInventory(name),
          ctx + ": InventoryStone is in the chain only for the two subclasses");
    check(stone->messageClass() != nullptr &&
              std::string(stone->messageClass()->name) == binary,
          ctx + ": messageClass name");

    check(stone->stackable, ctx + ": stackable");
    check(!stone->bones, ctx + ": bones keeps Item's default");
    check(stone->unique == (std::string(name) == "StoneOfEnchantment"),
          ctx + ": unique exactly where Java sets it");
    check(stone->isIdentified(), ctx + ": isIdentified() is true");
    check(!stone->isUpgradable(), ctx + ": isUpgradable() is false");

    if (isInventory(name)) {
        check(stone->defaultAction().equals("USE"),
              ctx + ": InventoryStone defaults to AC_USE");
    } else {
        check(stone->defaultAction().equals("THROW"),
              ctx + ": Runestone defaults to AC_THROW");
    }

    if (std::string(name) == "StoneOfEnchantment") {
        checkEq(stone->value(), 30, ctx + ": value() = 30 * quantity");
        checkEq(stone->energyVal(), 5, ctx + ": energyVal() = 5 * quantity");
    } else {
        checkEq(stone->value(), 15, ctx + ": value() = 15 * quantity");
        checkEq(stone->energyVal(), 3, ctx + ": energyVal() = 3 * quantity");
    }
}

void testBundleRoundTrip() {
    const std::string binary = kPrefix + std::string("StoneOfFear");
    spd::Bundle saved;
    stones::StoneOfFear stone;
    stone.storeInBundle(saved);
    const std::vector<std::string> wantKeys = {
        "quantity", "level", "levelKnown", "cursed", "cursedKnown", "kept_lost"};
    check(saved.getKeys() == wantKeys,
          "StoneOfFear: save key order is Item's (Runestone adds none)");

    saved.putString("__className", binary.c_str());
    spd::Bundle parent;
    parent.putBundle("it", saved);
    spd::Bundlable* const raw = parent.get("it");
    check(raw != nullptr,
          "StoneOfFear: Bundle.get restores through the registry");
    if (raw == nullptr) return;
    const spd::Ref<stones::Runestone> restored(
        static_cast<stones::Runestone*>(raw));
    check(std::string(restored->javaClassName()) == binary,
          "StoneOfFear: restored class");
    check(restored->stackable, "StoneOfFear: restored stackable");
}

// -- fatal guards: each case MUST abort ---------------------------------------

void caseBlastActivate() {
    stones::StoneOfBlast stone;
    stone.activate(0);  // needs the bomb/actors/effects helpers
}

void caseBlinkOnThrow() {
    stones::StoneOfBlink stone;
    stone.onThrow(0);  // needs Ballistica/Actor
}

void caseBlinkThrowPos() {
    stones::StoneOfBlink stone;
    stone.throwPos(nullptr, 0);  // needs Ballistica
}

void caseDetectUsable() {
    stones::StoneOfDetectMagic stone;
    items::Item item;
    stone.usableOnItem(item);  // needs EquipableItem/Wand/Weapon/Armor
}

void caseDetectSelect() {
    stones::StoneOfDetectMagic stone;
    items::Item item;
    stone.onItemSelected(item);  // needs the item-selection effect
}

struct Case {
    const char* name;
    void (*fn)();
};

const Case kCases[] = {
    {"blast-activate", caseBlastActivate},
    {"blink-onthrow", caseBlinkOnThrow},
    {"blink-throwpos", caseBlinkThrowPos},
    {"detect-usable", caseDetectUsable},
    {"detect-select", caseDetectSelect},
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
        std::string cmd = "\"" + exe + "\" " + c.name;
        int rc = std::system(cmd.c_str());
        // Windows aborts return negative NTSTATUS codes (e.g. 0xc0000409),
        // so never test rc > 0. -1 means system() itself failed to run the
        // child; the sentinels mean the guard is missing.
        bool died = rc != 0 && rc != -1 && rc != kSurvived && rc != kBadCase;
        std::printf("  %-20s -> child exit %d (%s)\n", c.name, rc,
                    died ? "aborted as expected" : "DID NOT ABORT");
        if (!died) ++failures;
    }
    return failures == 0 ? 0 : 1;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc > 1) return runChild(argv[1]);

    // spd_core is a STATIC library: an object file with no referenced symbol
    // is never linked, and the generated TU holds only static registration
    // objects. Constructing one generated class pulls the TU into the link so
    // every SPD_REGISTER_CLASS in it runs.
    {
        stones::StoneOfFear linkAnchor;
        (void)linkAnchor;
    }

    testHeaderSet();
    for (const char* name : kExpected) testOne(name);
    testPreferredBag();
    testBundleRoundTrip();

    const std::string exe = selfExePath();
    if (exe.empty()) {
        std::fprintf(stderr, "FAIL: cannot locate this binary for re-exec\n");
        ++g_failures;
    } else if (runParent(exe) != 0) {
        ++g_failures;
    }

    if (g_failures == 0) {
        std::printf("test_generated_stones: all %d checks passed\n", g_checks);
        return 0;
    }
    std::fprintf(stderr, "test_generated_stones: %d of %d checks FAILED\n",
                 g_failures, g_checks);
    return 1;
}
