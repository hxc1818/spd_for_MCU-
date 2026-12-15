// Test for the migrated runestone family
// (src/game/.../items/stones/generated_stones.generated.h).
//
// WHAT THIS PINS, after Wave 30B hand-ported every concrete runestone:
//   * the umbrella header: `#pragma once`, exactly the twelve StoneOf*.h
//     includes, and NO class definition (the classes live in their own
//     headers now);
//   * the generated translation unit is empty: no stub bodies, no
//     unportedMethod() calls, no SPD_REGISTER_CLASS, and at most the umbrella
//     include;
//   * registry resolution by JVM BINARY name -- the exact string a save file
//     stores -- plus newInstance(), javaClassName(), the isInstanceOf chain
//     Runestone -> Item (and InventoryStone for the four use-on-item stones)
//     and the Messages chain;
//   * the inherited stone data: stackable, always identified, never
//     upgradable, defaultAction THROW (USE for InventoryStone), unique only
//     where Java sets it, value()/energyVal() 15/3 per quantity (30/5 for the
//     two stones whose Java body overrides them);
//   * one Bundle round trip on StoneOfFear: the stones add no save keys and
//     the registry restores it.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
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

std::string stonesDir() {
    return std::string(SPD_SOURCE_DIR) +
        "/src/game/com/shatteredpixel/shatteredpixeldungeon/items/stones/";
}

// The twelve hand-ported stones, and which of them Java makes
// InventoryStones (StoneOfAugmentation, StoneOfDetectMagic,
// StoneOfEnchantment and StoneOfIntuition all `extends InventoryStone`).
const char* const kExpected[] = {
    "StoneOfAggression",   "StoneOfAugmentation", "StoneOfBlast",
    "StoneOfBlink",        "StoneOfClairvoyance", "StoneOfDeepSleep",
    "StoneOfDetectMagic",  "StoneOfEnchantment",  "StoneOfFear",
    "StoneOfFlock",        "StoneOfIntuition",    "StoneOfShock",
};

const char* const kInventory[] = {"StoneOfAugmentation", "StoneOfDetectMagic",
                                  "StoneOfEnchantment", "StoneOfIntuition"};

bool isInventory(const std::string& name) {
    for (const char* n : kInventory) {
        if (name == n) return true;
    }
    return false;
}

bool isValueOverride(const std::string& name) {
    return name == "StoneOfAugmentation" || name == "StoneOfEnchantment";
}

// Code lines only: the file's own comments explain what was removed.
std::vector<std::string> codeLines(const std::string& text) {
    std::vector<std::string> out;
    std::istringstream in(text);
    std::string line;
    while (std::getline(in, line)) {
        std::size_t first = line.find_first_not_of(" \t");
        if (first == std::string::npos) continue;
        if (line.compare(first, 2, "//") == 0) continue;
        out.push_back(line);
    }
    return out;
}

// -- umbrella header ---------------------------------------------------------

void testUmbrellaHeader() {
    const std::string text = readFile(stonesDir() + "generated_stones.generated.h");
    check(text.find("#pragma once") != std::string::npos,
          "umbrella: has #pragma once");

    std::set<std::string> includes;
    std::istringstream in(text);
    std::string line;
    bool hasClassDefinition = false;
    while (std::getline(in, line)) {
        const std::size_t first = line.find_first_not_of(" \t");
        if (first == std::string::npos) continue;
        const std::string trimmed = line.substr(first);
        if (trimmed.rfind("#include", 0) == 0) {
            const std::size_t begin = trimmed.find("StoneOf");
            const std::size_t end = trimmed.rfind(".h");
            if (begin != std::string::npos && end != std::string::npos &&
                begin < end) {
                includes.insert(trimmed.substr(begin, end - begin));
            }
        }
        if (trimmed.rfind("class ", 0) == 0 &&
            trimmed.find('{') != std::string::npos) {
            hasClassDefinition = true;
        }
    }

    checkEq(static_cast<long long>(includes.size()), 12,
            "umbrella: includes the twelve StoneOf*.h headers");
    for (const char* name : kExpected) {
        check(includes.count(name) == 1, std::string("umbrella: includes ") +
                                            name + ".h");
    }
    check(!hasClassDefinition, "umbrella: defines no classes");
}

// -- the migrated .cpp is an empty TU ----------------------------------------

void testEmptyTranslationUnit() {
    const std::string text =
        readFile(stonesDir() + "generated_stones.generated.cpp");
    const std::vector<std::string> lines = codeLines(text);

    int includes = 0;
    for (const std::string& line : lines) {
        if (line.find("#include") != std::string::npos) {
            ++includes;
            check(line.find("generated_stones.generated.h") !=
                      std::string::npos,
                  "empty TU: the only include is the umbrella");
        }
        check(line.find("SPD_REGISTER_CLASS") == std::string::npos,
              "empty TU: no SPD_REGISTER_CLASS");
        check(line.find("unportedMethod") == std::string::npos,
              "empty TU: no stub body");
        check(line.find("::") == std::string::npos ||
                  line.find("#include") != std::string::npos,
              "empty TU: no method definition");
    }
    check(includes <= 1, "empty TU: at most the umbrella include");
}

// -- identity / Messages chains ----------------------------------------------

std::vector<std::string> messageChain(const spdn::messages::MessageClass* c) {
    std::vector<std::string> chain;
    while (c != nullptr) {
        chain.push_back(c->name);
        c = c->superclass;
    }
    return chain;
}

bool chainContains(const std::vector<std::string>& chain,
                   const char* name) {
    for (const std::string& s : chain) {
        if (s == name) return true;
    }
    return false;
}

// Constructing one of each keeps every hand-ported TU in the link (and thus
// every SPD_REGISTER_CLASS initializer).
void linkEveryStone() {
    (void)spd::makeRef<stones::StoneOfAggression>();
    (void)spd::makeRef<stones::StoneOfAugmentation>();
    (void)spd::makeRef<stones::StoneOfBlast>();
    (void)spd::makeRef<stones::StoneOfBlink>();
    (void)spd::makeRef<stones::StoneOfClairvoyance>();
    (void)spd::makeRef<stones::StoneOfDeepSleep>();
    (void)spd::makeRef<stones::StoneOfDetectMagic>();
    (void)spd::makeRef<stones::StoneOfEnchantment>();
    (void)spd::makeRef<stones::StoneOfFear>();
    (void)spd::makeRef<stones::StoneOfFlock>();
    (void)spd::makeRef<stones::StoneOfIntuition>();
    (void)spd::makeRef<stones::StoneOfShock>();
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

    check(std::string(stone->javaClassName()) == binary,
          ctx + ": javaClassName");
    check(stone->isInstanceOf(binary.c_str()), ctx + ": isInstanceOf itself");
    check(stone->isInstanceOf(kRunestone), ctx + ": isInstanceOf(Runestone)");
    check(stone->isInstanceOf(kItem), ctx + ": isInstanceOf(Item)");
    check(stone->isInstanceOf(kInventoryStone) == isInventory(name),
          ctx + ": InventoryStone is in the chain only for its subclasses");

    const std::vector<std::string> chain =
        messageChain(stone->messageClass());
    check(chain.size() >= 4, ctx + ": message chain length");
    if (!chain.empty()) {
        check(chain[0] == binary, ctx + ": messageClass starts at itself");
    }
    check(chainContains(chain, kRunestone), ctx + ": chain has Runestone");
    check(chainContains(chain, kItem), ctx + ": chain has Item");
    check(chainContains(chain, "java.lang.Object"),
          ctx + ": chain ends at Object");
    check(chainContains(chain, kInventoryStone) == isInventory(name),
          ctx + ": chain has InventoryStone only for its subclasses");

    check(stone->stackable, ctx + ": stackable");
    check(stone->isIdentified(), ctx + ": isIdentified() is true");
    check(!stone->isUpgradable(), ctx + ": isUpgradable() is false");
    check(stone->unique == (std::string(name) == "StoneOfEnchantment"),
          ctx + ": unique exactly where Java sets it");

    if (isInventory(name)) {
        check(stone->defaultAction().equals("USE"),
              ctx + ": InventoryStone defaults to AC_USE");
    } else {
        check(stone->defaultAction().equals("THROW"),
              ctx + ": Runestone defaults to AC_THROW");
    }

    if (isValueOverride(name)) {
        checkEq(stone->value(), 30, ctx + ": value() = 30 * quantity");
        checkEq(stone->energyVal(), 5, ctx + ": energyVal() = 5 * quantity");
    } else {
        checkEq(stone->value(), 15, ctx + ": value() = 15 * quantity");
        checkEq(stone->energyVal(), 3, ctx + ": energyVal() = 3 * quantity");
    }
}

// -- one Bundle round trip ---------------------------------------------------

void testBundleRoundTrip() {
    const std::string binary = kPrefix + std::string("StoneOfFear");
    spd::Bundle saved;
    const spd::Ref<stones::StoneOfFear> stone =
        spd::makeRef<stones::StoneOfFear>();
    stone->storeInBundle(saved);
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

}  // namespace

int main() {
    linkEveryStone();
    testUmbrellaHeader();
    testEmptyTranslationUnit();
    for (const char* name : kExpected) testOne(name);
    testBundleRoundTrip();

    if (g_failures == 0) {
        std::printf("test_generated_stones: all %d checks passed\n", g_checks);
        return 0;
    }
    std::fprintf(stderr, "test_generated_stones: %d of %d checks FAILED\n",
                 g_failures, g_checks);
    return 1;
}
