// Golden test for the potion family (src/game/.../items/potions/PotionOf*.h).
// The family is fully hand-ported now, so generated_potions.generated.{h,cpp}
// no longer exists; the class list below is the hand-ported set.
//
// WHAT THIS PINS, for every potion:
//   * registry resolution by JVM BINARY name -- the exact string a save file
//     stores.
//   * stackable, bones and unique from the Java initializer, and
//     value()/energyVal() from the class's own formula against
//     tests/items/potion_golden.txt, produced by the REAL Java potion classes
//     (tests/items/java/com/goldenitems/GenPotionGolden.java). The golden also
//     pins talentFactor/talentChance, but they are protected in Java's Potion
//     (and here), so only the generator unit test can check that mapping.
//   * the Messages name key before and after identification: the unknown
//     colour name (Potion's handler==null branch) and the real name (Potion's
//     isKnown() branch, reached through anonymize() exactly as in Java).
//   * a Bundle round trip: the save key order is Item's (Potion adds none),
//     the registry restores the class from __className.
//   * '$' registry resolution through the nested Potion$PlaceHolder.
//   * the must-throw/can-throw default actions after identify().
//   * the hand-ported class list equals the golden's.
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
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/Potion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfExperience.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfFrost.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfHaste.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfHealing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfInvisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfLevitation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfLiquidFlame.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfMindVision.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfParalyticGas.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfStrength.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfToxicGas.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace potions = spdn::items::potions;

const char* const kPotion =
    "com.shatteredpixel.shatteredpixeldungeon.items.potions.Potion";
const char* const kPlaceHolder =
    "com.shatteredpixel.shatteredpixeldungeon.items.potions.Potion$PlaceHolder";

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

std::vector<std::string> split(const std::string& s, char sep) {
    std::vector<std::string> out;
    std::string cur;
    for (const char c : s) {
        if (c == sep) {
            out.push_back(cur);
            cur.clear();
        } else {
            cur += c;
        }
    }
    out.push_back(cur);
    return out;
}

// The golden escapes newlines/tabs/backslashes in text fields.
std::string unescape(const std::string& s) {
    std::string out;
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s[i] != '\\' || i + 1 >= s.size()) {
            out += s[i];
            continue;
        }
        const char n = s[++i];
        switch (n) {
            case 'n': out += '\n'; break;
            case 't': out += '\t'; break;
            case 'r': out += '\r'; break;
            case '\\': out += '\\'; break;
            default: out += n; break;
        }
    }
    return out;
}

struct Golden {
    std::string binary;
    bool stackable = false;
    bool bones = false;
    bool unique = false;
    int value = 0;
    int energyVal = 0;
    std::string nameKey;
    std::string unknown;
    std::string name;
};

std::string field(const std::vector<std::string>& fields, const char* key,
                  const std::string& binary) {
    const std::string prefix = std::string(key) + "=";
    for (const std::string& f : fields) {
        if (f.rfind(prefix, 0) == 0) {
            return f.substr(prefix.size());
        }
    }
    std::fprintf(stderr, "FAIL: golden for %s has no %s\n", binary.c_str(), key);
    ++g_failures;
    return "";
}

int intField(const std::vector<std::string>& fields, const char* key,
             const std::string& binary) {
    return std::atoi(field(fields, key, binary).c_str());
}

std::vector<Golden> loadGolden() {
    const std::string path = std::string(SPD_SOURCE_DIR) +
        "/tests/items/potion_golden.txt";
    std::istringstream in(readFile(path));
    std::vector<Golden> out;
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;
        const std::vector<std::string> parts = split(line, '\t');
        if (parts.size() < 3 || parts[0] != "potion") continue;
        Golden g;
        g.binary = parts[1];
        const std::vector<std::string> fields(parts.begin() + 2, parts.end());
        g.stackable = field(fields, "stackable", g.binary) == "true";
        g.bones = field(fields, "bones", g.binary) == "true";
        g.unique = field(fields, "unique", g.binary) == "true";
        g.value = intField(fields, "value", g.binary);
        g.energyVal = intField(fields, "energyVal", g.binary);
        g.nameKey = field(fields, "namekey", g.binary);
        g.unknown = unescape(field(fields, "unknown", g.binary));
        g.name = unescape(field(fields, "name", g.binary));
        out.push_back(g);
    }
    return out;
}

// The hand-ported class list: every concrete potion of items/potions is a
// hand-written class now, so "every potion" is this list, not a generated
// file's contents. It is kept next to the golden on purpose: a potion that
// disappears from either side fails the set comparison below.
std::vector<std::string> familyClassNames() {
    return {
        "PotionOfExperience",
        "PotionOfFrost",
        "PotionOfHaste",
        "PotionOfHealing",
        "PotionOfInvisibility",
        "PotionOfLevitation",
        "PotionOfLiquidFlame",
        "PotionOfMindVision",
        "PotionOfParalyticGas",
        "PotionOfStrength",
        "PotionOfToxicGas",
    };
}

const char* const kPotionPackage =
    "com.shatteredpixel.shatteredpixeldungeon.items.potions.";

void testGeneratedSetMatchesGolden(const std::vector<Golden>& golden) {
    std::set<std::string> fromGolden;
    for (const Golden& g : golden) fromGolden.insert(g.binary);

    std::set<std::string> fromHeader;
    for (const std::string& name : familyClassNames()) {
        fromHeader.insert(kPotionPackage + name);
    }
    checkEq(static_cast<long long>(fromHeader.size()), 11,
            "the potion family declares 11 potions");
    check(fromGolden == fromHeader,
          "golden set equals the hand-ported family's class set");
}

void testOne(const Golden& g) {
    const std::string ctx = g.binary;

    check(spd::findClass(g.binary.c_str()) != nullptr,
          ctx + ": registry resolves the binary name");

    spd::Bundlable* const raw = spd::newInstance(g.binary.c_str());
    check(raw != nullptr, ctx + ": newInstance");
    if (raw == nullptr) return;
    const spd::Ref<potions::Potion> potion(
        static_cast<potions::Potion*>(raw));

    check(std::string(potion->javaClassName()) == g.binary,
          ctx + ": javaClassName");
    check(potion->isInstanceOf(kPotion), ctx + ": isInstanceOf(Potion)");
    check(potion->messageClass() != nullptr &&
              std::string(potion->messageClass()->name) == g.binary,
          ctx + ": messageClass name");

    // ---- data against the Java golden ----
    check(potion->stackable == g.stackable, ctx + ": stackable");
    check(potion->bones == g.bones, ctx + ": bones");
    check(potion->unique == g.unique, ctx + ": unique");
    // talentFactor/talentChance are protected in Java's Potion too, so the
    // golden pins them but no external C++ test can read them; the generator
    // unit test covers the field mapping.
    check(!potion->isUpgradable(), ctx + ": isUpgradable() is false");

    // ---- name key: unknown colour, then the real name ------------------
    check(potion->name().equals(g.unknown.c_str()),
          ctx + ": unknown name is the colour text");
    check(!potion->isKnown(), ctx + ": starts unknown");
    potion->anonymize();
    check(potion->isKnown(), ctx + ": anonymize() makes it known");
    check(potion->isIdentified(), ctx + ": isIdentified() follows isKnown()");

    spd::String text;
    const bool found = spdn::messages::Messages::lookup(
        spd::String(g.nameKey.c_str()), &text);
    check(found, ctx + ": name key exists in the baked messages");
    if (found) {
        check(text.equals(g.name.c_str()), ctx + ": name text at " + g.nameKey);
        check(potion->name().equals(g.name.c_str()), ctx + ": potion name");
    }
    checkEq(potion->value(), g.value, ctx + ": value()");
    checkEq(potion->energyVal(), g.energyVal, ctx + ": energyVal()");

    // ---- Bundle round trip ----
    spd::Bundle saved;
    potion->storeInBundle(saved);
    const std::vector<std::string> wantKeys = {
        "quantity", "level", "levelKnown", "cursed", "cursedKnown", "kept_lost"};
    check(saved.getKeys() == wantKeys,
          ctx + ": save key order is Item's (Potion adds no state)");

    saved.putString("__className", g.binary.c_str());
    spd::Bundle parent;
    parent.putBundle("it", saved);
    spd::Bundlable* const raw2 = parent.get("it");
    check(raw2 != nullptr, ctx + ": Bundle.get restores through the registry");
    if (raw2 != nullptr) {
        const spd::Ref<potions::Potion> restored(
            static_cast<potions::Potion*>(raw2));
        check(std::string(restored->javaClassName()) == g.binary,
              ctx + ": restored class");
        check(restored->stackable, ctx + ": restored stackable");
        restored->anonymize();
        checkEq(restored->value(), g.value, ctx + ": restored value()");
    }
}

// PotionOfHealing specifically: its static heal()/cure() helpers are tested
// in test_wave29_potions.cpp, so this file pins only the data and the price
// formula.
void testPotionOfHealing() {
    const spd::Ref<potions::Potion> p =
        spd::makeRef<potions::PotionOfHealing>();
    check(p->bones, "healing: bones");
    checkEq(p->value(), 30, "healing: value() while unknown");
    p->anonymize();
    checkEq(p->value(), 30, "healing: value() after identify");
    checkEq(p->energyVal(), 6, "healing: energyVal()");
}

// The nested '$' class the registry must also know.
void testPlaceHolder() {
    check(spd::findClass(kPlaceHolder) != nullptr,
          "registry resolves Potion$PlaceHolder");
    spd::Bundlable* const raw = spd::newInstance(kPlaceHolder);
    check(raw != nullptr, "newInstance(Potion$PlaceHolder)");
    if (raw == nullptr) return;
    const spd::Ref<potions::Potion> holder(
        static_cast<potions::Potion::PlaceHolder*>(raw));
    check(std::string(holder->javaClassName()) == kPlaceHolder,
          "PlaceHolder javaClassName is the '$' binary name");
    check(holder->isInstanceOf(kPotion),
          "PlaceHolder isInstanceOf(Potion)");
    check(holder->messageClass() != nullptr &&
              std::string(holder->messageClass()->name) == kPlaceHolder,
          "PlaceHolder messageClass name");
    check(holder->info().empty(), "PlaceHolder info() is empty");
}

// After identify(), Potion's default action consults the must/can-throw
// sets by binary name. This runs last: identify() marks the class known
// globally, which would change the unknown-name checks above.
void testDefaultActions() {
    {
        const spd::Ref<potions::Potion> p =
            spd::makeRef<potions::PotionOfToxicGas>();
        check(p->defaultAction().equals("DRINK"),
              "toxic gas: DRINK while unknown");
        p->identify(false);
        check(p->defaultAction().equals("THROW"),
              "toxic gas: must-throw after identify is THROW");
    }
    {
        const spd::Ref<potions::Potion> p =
            spd::makeRef<potions::PotionOfLevitation>();
        p->identify(false);
        check(p->defaultAction().equals("CHOOSE"),
              "levitation: can-throw after identify is CHOOSE");
    }
    {
        const spd::Ref<potions::Potion> p =
            spd::makeRef<potions::PotionOfHaste>();
        p->identify(false);
        check(p->defaultAction().equals("DRINK"),
              "haste: ordinary potion stays DRINK");
    }
}

}  // namespace

int main() {
    // spd_core is a STATIC library: an object file with no referenced symbol
    // is never linked, and each potion's TU holds only static registration
    // objects. Constructing one of each pulls every potion TU into the link
    // so every SPD_REGISTER_CLASS runs.
    {
        potions::PotionOfExperience experience;
        potions::PotionOfFrost frost;
        potions::PotionOfHaste haste;
        potions::PotionOfHealing healing;
        potions::PotionOfInvisibility invisibility;
        potions::PotionOfLevitation levitation;
        potions::PotionOfLiquidFlame liquidFlame;
        potions::PotionOfMindVision mindVision;
        potions::PotionOfParalyticGas paralyticGas;
        potions::PotionOfStrength strength;
        potions::PotionOfToxicGas toxicGas;
        (void)experience;
        (void)frost;
        (void)haste;
        (void)healing;
        (void)invisibility;
        (void)levitation;
        (void)liquidFlame;
        (void)mindVision;
        (void)paralyticGas;
        (void)strength;
        (void)toxicGas;
    }

    const std::vector<Golden> golden = loadGolden();
    checkEq(static_cast<long long>(golden.size()), 11,
            "golden has 11 potions");
    testGeneratedSetMatchesGolden(golden);
    for (const Golden& g : golden) {
        testOne(g);
    }
    testPotionOfHealing();
    testPlaceHolder();
    testDefaultActions();

    if (g_failures == 0) {
        std::printf("test_generated_potions: all %d checks passed\n",
                    g_checks);
        return 0;
    }
    std::fprintf(stderr, "test_generated_potions: %d of %d checks FAILED\n",
                 g_failures, g_checks);
    return 1;
}
