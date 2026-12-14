// Golden test for the generated armour pieces
// (src/game/.../items/armor/generated_armor_pieces.generated.h).
//
// WHAT THIS PINS, for every generated armour piece:
//   * registry resolution by JVM BINARY name -- the exact string a save file
//     stores.
//   * tier, DRMin/DRMax at two levels, STRReq and value against
//     tests/items/armor_golden.txt, produced by the REAL Java armour classes
//     (tests/items/java/com/goldenitems/GenArmorGolden.java). tier is the whole
//     point of the generated constructor: `public LeatherArmor() { super(2); }`
//     must land in Armor's tier field.
//   * the Messages name key: name() equals the text stored under the Java key.
//   * a Bundle round trip: the save key order is Item+Armor's, the registry
//     restores the class from __className, and the restored object keeps its
//     tier.
//   * the generated header's class list equals the golden's.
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
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/generated_armor_pieces.generated.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace armor = spdn::items::armor;

const char* const kArmor =
    "com.shatteredpixel.shatteredpixeldungeon.items.armor.Armor";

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

struct Golden {
    std::string binary;
    int tier = 0, drmin0 = 0, drmin5 = 0, drmax0 = 0, drmax5 = 0;
    int strreq0 = 0, strreq = 0, value = 0;
    std::string nameKey;
    std::string name;
};

int intField(const std::vector<std::string>& fields, const char* key,
             const std::string& binary) {
    const std::string prefix = std::string(key) + "=";
    for (const std::string& f : fields) {
        if (f.rfind(prefix, 0) == 0) {
            return std::atoi(f.c_str() + prefix.size());
        }
    }
    std::fprintf(stderr, "FAIL: golden for %s has no %s\n", binary.c_str(), key);
    ++g_failures;
    return 0;
}

std::string strField(const std::vector<std::string>& fields, const char* key,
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

std::vector<Golden> loadGolden() {
    const std::string path = std::string(SPD_SOURCE_DIR) +
        "/tests/items/armor_golden.txt";
    std::istringstream in(readFile(path));
    std::vector<Golden> out;
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;
        const std::vector<std::string> parts = split(line, '\t');
        if (parts.size() < 3 || parts[0] != "armor") continue;
        Golden g;
        g.binary = parts[1];
        const std::vector<std::string> fields(parts.begin() + 2, parts.end());
        g.tier = intField(fields, "tier", g.binary);
        g.drmin0 = intField(fields, "drmin0", g.binary);
        g.drmin5 = intField(fields, "drmin5", g.binary);
        g.drmax0 = intField(fields, "drmax0", g.binary);
        g.drmax5 = intField(fields, "drmax5", g.binary);
        g.strreq0 = intField(fields, "strreq0", g.binary);
        g.strreq = intField(fields, "strreq", g.binary);
        g.value = intField(fields, "value", g.binary);
        g.nameKey = strField(fields, "namekey", g.binary);
        g.name = strField(fields, "name", g.binary);
        out.push_back(g);
    }
    return out;
}

// The class list straight from the generated header, so "every generated
// armour piece" is the file's own definition, not a second hand-kept list.
std::vector<std::string> generatedClassNames() {
    const std::string path = std::string(SPD_SOURCE_DIR) +
        "/src/game/com/shatteredpixel/shatteredpixeldungeon/items/armor/"
        "generated_armor_pieces.generated.h";
    std::istringstream in(readFile(path));
    std::vector<std::string> out;
    std::string line;
    const std::string prefix = "class ";
    const std::string marker = " : public Armor {";
    while (std::getline(in, line)) {
        if (line.rfind(prefix, 0) != 0) continue;
        const std::size_t pos = line.find(marker);
        if (pos == std::string::npos) continue;
        out.push_back(line.substr(prefix.size(), pos - prefix.size()));
    }
    return out;
}

const char* const kArmorPackage =
    "com.shatteredpixel.shatteredpixeldungeon.items.armor.";

void testGeneratedSetMatchesGolden(const std::vector<Golden>& golden) {
    std::set<std::string> fromGolden;
    for (const Golden& g : golden) fromGolden.insert(g.binary);

    std::set<std::string> fromHeader;
    for (const std::string& name : generatedClassNames()) {
        fromHeader.insert(kArmorPackage + name);
    }
    checkEq(static_cast<long long>(fromHeader.size()), 4,
            "generated header declares 4 armour pieces");
    check(fromGolden == fromHeader,
          "golden set equals the generated header's class set");
}

void testOne(const Golden& g) {
    const std::string ctx = g.binary;

    check(spd::findClass(g.binary.c_str()) != nullptr,
          ctx + ": registry resolves the binary name");

    spd::Bundlable* const raw = spd::newInstance(g.binary.c_str());
    check(raw != nullptr, ctx + ": newInstance");
    if (raw == nullptr) return;
    const spd::Ref<armor::Armor> armor(
        static_cast<armor::Armor*>(raw));

    check(std::string(armor->javaClassName()) == g.binary,
          ctx + ": javaClassName");
    check(armor->isInstanceOf(kArmor), ctx + ": isInstanceOf(Armor)");
    check(armor->messageClass() != nullptr &&
              std::string(armor->messageClass()->name) == g.binary,
          ctx + ": messageClass name");

    // ---- stats against the Java golden ----
    checkEq(armor->tier, g.tier, ctx + ": tier from super(tier)");
    checkEq(armor->DRMin(0), g.drmin0, ctx + ": DRMin(0)");
    checkEq(armor->DRMin(5), g.drmin5, ctx + ": DRMin(5)");
    checkEq(armor->DRMax(0), g.drmax0, ctx + ": DRMax(0)");
    checkEq(armor->DRMax(5), g.drmax5, ctx + ": DRMax(5)");
    checkEq(armor->STRReq(0), g.strreq0, ctx + ": STRReq(0)");
    checkEq(armor->STRReq(), g.strreq, ctx + ": STRReq()");
    checkEq(armor->value(), g.value, ctx + ": value()");

    // ---- name key: the Java key resolves to the same text ----
    spd::String text;
    const bool found = spdn::messages::Messages::lookup(
        spd::String(g.nameKey.c_str()), &text);
    check(found, ctx + ": name key exists in the baked messages");
    if (found) {
        check(text.equals(g.name.c_str()), ctx + ": name text at " + g.nameKey);
        check(armor->name().equals(g.name.c_str()), ctx + ": armor name");
    }

    // ---- Bundle round trip ----
    spd::Bundle saved;
    armor->storeInBundle(saved);
    const std::vector<std::string> wantKeys = {
        "quantity",           "level",              "levelKnown",
        "cursed",             "cursedKnown",        "kept_lost",
        "uses_left_to_id",    "available_uses",     "glyph_hardened",
        "curse_infusion_bonus", "mastery_potion_bonus", "augment"};
    check(saved.getKeys() == wantKeys,
          ctx + ": save key order is Item+Armor's (no new state)");

    saved.putString("__className", g.binary.c_str());
    spd::Bundle parent;
    parent.putBundle("it", saved);
    spd::Bundlable* const raw2 = parent.get("it");
    check(raw2 != nullptr, ctx + ": Bundle.get restores through the registry");
    if (raw2 != nullptr) {
        const spd::Ref<armor::Armor> restored(
            static_cast<armor::Armor*>(raw2));
        check(std::string(restored->javaClassName()) == g.binary,
              ctx + ": restored class");
        checkEq(restored->tier, g.tier, ctx + ": restored tier");
        checkEq(restored->DRMax(5), g.drmax5, ctx + ": restored DRMax(5)");
    }
}

}  // namespace

int main() {
    // spd_core is a STATIC library: an object file with no referenced symbol
    // is never linked, and the generated TU holds only static registration
    // objects. Constructing one generated class pulls the TU into the link so
    // every SPD_REGISTER_CLASS in it runs.
    {
        armor::PlateArmor linkAnchor;
        (void)linkAnchor;
    }

    const std::vector<Golden> golden = loadGolden();
    checkEq(static_cast<long long>(golden.size()), 4, "golden has 4 armour pieces");
    testGeneratedSetMatchesGolden(golden);
    for (const Golden& g : golden) {
        testOne(g);
    }

    if (g_failures == 0) {
        std::printf("test_generated_armor: all %d checks passed\n", g_checks);
        return 0;
    }
    std::fprintf(stderr, "test_generated_armor: %d of %d checks FAILED\n",
                 g_failures, g_checks);
    return 1;
}
