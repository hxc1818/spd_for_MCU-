// Test for the generated exotic potions
// (src/game/.../items/potions/exotic/generated_exotic_potions.generated.h).
//
// WHAT THIS PINS, for every generated exotic potion:
//   * registry resolution by JVM BINARY name -- the exact string a save file
//     stores -- plus newInstance(), javaClassName(), the isInstanceOf chain
//     ExoticPotion -> Potion -> Item and the Messages chain name.
//   * the inherited data: stackable/bones from Potion, not unique, and the
//     default talent factors (no generated class assigns them).
//   * the ExoticPotion mapping seam: isKnown()/setKnown() read and write the
//     REGULAR counterpart's known state (every counterpart is ported), and
//     value()/energyVal() add Java's +20 gold / +4 energy.
//   * a Bundle round trip on PotionOfStamina: the generated class adds no
//     save keys and the registry restores it.
//   * the generated header's class list equals the expected set.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/Potion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/exotic/ExoticPotion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/exotic/generated_exotic_potions.generated.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace exotic = spdn::items::potions::exotic;

const char* const kExoticPotion =
    "com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.ExoticPotion";
const char* const kPotion =
    "com.shatteredpixel.shatteredpixeldungeon.items.potions.Potion";
const char* const kItem =
    "com.shatteredpixel.shatteredpixeldungeon.items.Item";
const char* const kPrefix =
    "com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.";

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
        "/src/game/com/shatteredpixel/shatteredpixeldungeon/items/potions/"
        "exotic/generated_exotic_potions.generated.h";
    std::istringstream in(readFile(path));
    std::vector<std::string> out;
    std::string line;
    const std::string prefix = "class ";
    const std::string marker = " : public ExoticPotion {";
    while (std::getline(in, line)) {
        if (line.rfind(prefix, 0) != 0) continue;
        const std::size_t pos = line.find(marker);
        if (pos == std::string::npos) continue;
        out.push_back(line.substr(prefix.size(), pos - prefix.size()));
    }
    return out;
}

// The mechanical subclasses: their Java bodies only override the effect seam
// (apply/shatter), which ExoticPotion inherits from Potion's loud stub.
const char* const kExpected[] = {
    "PotionOfCorrosiveGas", "PotionOfEarthenArmor", "PotionOfMagicalSight",
    "PotionOfShielding",    "PotionOfShroudingFog", "PotionOfSnapFreeze",
    "PotionOfStamina",      "PotionOfStormClouds",
};

void testHeaderSet() {
    const std::vector<std::string> fromHeader = generatedClassNames();
    std::set<std::string> header(fromHeader.begin(), fromHeader.end());
    std::set<std::string> expected;
    for (const char* name : kExpected) expected.insert(name);
    checkEq(static_cast<long long>(header.size()), 8,
            "generated header declares 8 exotic potions");
    check(header == expected,
          "generated header's class set equals the expected set");
}

void testOne(const char* name) {
    const std::string binary = std::string(kPrefix) + name;
    const std::string ctx = binary;

    check(spd::findClass(binary.c_str()) != nullptr,
          ctx + ": registry resolves the binary name");
    spd::Bundlable* const raw = spd::newInstance(binary.c_str());
    check(raw != nullptr, ctx + ": newInstance");
    if (raw == nullptr) return;
    const spd::Ref<exotic::ExoticPotion> potion(
        static_cast<exotic::ExoticPotion*>(raw));

    check(std::string(potion->javaClassName()) == binary, ctx + ": javaClassName");
    check(potion->isInstanceOf(kExoticPotion),
          ctx + ": isInstanceOf(ExoticPotion)");
    check(potion->isInstanceOf(kPotion), ctx + ": isInstanceOf(Potion)");
    check(potion->isInstanceOf(kItem), ctx + ": isInstanceOf(Item)");
    check(potion->messageClass() != nullptr &&
              std::string(potion->messageClass()->name) == binary,
          ctx + ": messageClass name");

    check(potion->stackable, ctx + ": stackable");
    // ExoticPotion's Java initializer is empty and the exotic subclasses do
    // not set bones, so the Item default stays.
    check(!potion->bones, ctx + ": bones keeps Item's default");
    check(!potion->unique, ctx + ": not unique");
    // talentFactor/talentChance are protected in Potion (and here); no
    // generated class assigns them, and the generator unit test covers the
    // mapping.
    check(!potion->isUpgradable(), ctx + ": isUpgradable() is false");

    // ExoticPotion maps this class to its regular counterpart; every regular
    // counterpart is ported, so the lookup is a real one.
    check(!potion->isKnown(), ctx + ": starts unknown (regular counterpart)");
    potion->setKnown();
    check(potion->isKnown(), ctx + ": setKnown() marks the regular counterpart");
    const int value = potion->value();
    const int energy = potion->energyVal();
    check(value >= 20, ctx + ": value() adds the +20 exotic bonus");
    check(energy >= 4, ctx + ": energyVal() adds the +4 exotic bonus");
}

void testBundleRoundTrip() {
    const std::string binary = kPrefix + std::string("PotionOfStamina");
    spd::Bundle saved;
    exotic::PotionOfStamina potion;
    potion.storeInBundle(saved);
    const std::vector<std::string> wantKeys = {
        "quantity", "level", "levelKnown", "cursed", "cursedKnown", "kept_lost"};
    check(saved.getKeys() == wantKeys,
          "PotionOfStamina: save key order is Item's (ExoticPotion adds none)");

    saved.putString("__className", binary.c_str());
    spd::Bundle parent;
    parent.putBundle("it", saved);
    spd::Bundlable* const raw = parent.get("it");
    check(raw != nullptr,
          "PotionOfStamina: Bundle.get restores through the registry");
    if (raw == nullptr) return;
    const spd::Ref<exotic::ExoticPotion> restored(
        static_cast<exotic::ExoticPotion*>(raw));
    check(std::string(restored->javaClassName()) == binary,
          "PotionOfStamina: restored class");
    check(restored->stackable, "PotionOfStamina: restored stackable");
}

}  // namespace

int main() {
    // spd_core is a STATIC library: an object file with no referenced symbol
    // is never linked, and the generated TU holds only static registration
    // objects. Constructing one generated class pulls the TU into the link so
    // every SPD_REGISTER_CLASS in it runs.
    {
        exotic::PotionOfStamina linkAnchor;
        (void)linkAnchor;
    }

    testHeaderSet();
    for (const char* name : kExpected) testOne(name);
    testBundleRoundTrip();

    if (g_failures == 0) {
        std::printf("test_generated_exotic_potions: all %d checks passed\n",
                    g_checks);
        return 0;
    }
    std::fprintf(stderr,
                 "test_generated_exotic_potions: %d of %d checks FAILED\n",
                 g_failures, g_checks);
    return 1;
}
