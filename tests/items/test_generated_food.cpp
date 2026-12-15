// Golden test for the food items reached through the compatibility umbrella
// (src/game/.../items/food/generated_food.generated.h).
//
// The food family is fully hand-ported; the umbrella now forwards to the 11
// hand-written headers and declares no classes itself. This test keeps the
// Java golden valid:
//
// WHAT THIS PINS, for every golden food item:
//   * registry resolution by JVM BINARY name -- the exact string a save file
//     stores.
//   * stackable/bones/unique from the Java initializer, the food value
//     `energy` (from the Java initializer, which reads Hunger's constants) and
//     value() against tests/items/food_golden.txt, produced by the REAL Java
//     food classes (tests/items/java/com/goldenitems/GenFoodGolden.java).
//   * the Messages name key and text.
//   * a Bundle round trip: the save key order is Item's (Food adds none), the
//     registry restores the class from __className.
//   * the Food base's own data: stackable, bones, the Hunger magnitudes and
//     value = 10 * quantity.
//   * the umbrella includes all 11 hand-ported food headers, and every class
//     in the golden is among them.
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
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/Food.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/generated_food.generated.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace food = spdn::items::food;

const char* const kFood =
    "com.shatteredpixel.shatteredpixeldungeon.items.food.Food";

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
    float energy = 0.0f;
    int value = 0;
    std::string nameKey;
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
        "/tests/items/food_golden.txt";
    std::istringstream in(readFile(path));
    std::vector<Golden> out;
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;
        const std::vector<std::string> parts = split(line, '\t');
        if (parts.size() < 3 || parts[0] != "food") continue;
        Golden g;
        g.binary = parts[1];
        const std::vector<std::string> fields(parts.begin() + 2, parts.end());
        g.stackable = field(fields, "stackable", g.binary) == "true";
        g.bones = field(fields, "bones", g.binary) == "true";
        g.unique = field(fields, "unique", g.binary) == "true";
        g.energy = std::strtof(field(fields, "energy", g.binary).c_str(),
                              nullptr);
        g.value = intField(fields, "value", g.binary);
        g.nameKey = field(fields, "namekey", g.binary);
        g.name = unescape(field(fields, "name", g.binary));
        out.push_back(g);
    }
    return out;
}

// The header list straight from the umbrella, so "every hand-ported food" is
// the file's own definition, not a second hand-kept list.
std::vector<std::string> umbrellaHeaderNames() {
    const std::string path = std::string(SPD_SOURCE_DIR) +
        "/src/game/com/shatteredpixel/shatteredpixeldungeon/items/food/"
        "generated_food.generated.h";
    std::istringstream in(readFile(path));
    std::vector<std::string> out;
    std::string line;
    const std::string prefix = "#include \"";
    const std::string suffix = ".h\"";
    while (std::getline(in, line)) {
        if (line.rfind(prefix, 0) != 0) continue;
        const std::size_t end = line.rfind(suffix);
        if (end == std::string::npos) continue;
        const std::string inc = line.substr(prefix.size(), end - prefix.size());
        const std::size_t slash = inc.rfind('/');
        out.push_back(inc.substr(slash == std::string::npos ? 0 : slash + 1));
    }
    return out;
}

void testGeneratedSetMatchesGolden(const std::vector<Golden>& golden) {
    std::set<std::string> fromHeader;
    for (const std::string& name : umbrellaHeaderNames()) {
        fromHeader.insert(name);
    }
    checkEq(static_cast<long long>(fromHeader.size()), 11,
            "umbrella includes 11 hand-ported food headers");
    for (const Golden& g : golden) {
        const std::size_t dot = g.binary.rfind('.');
        const std::string simple = g.binary.substr(dot + 1);
        check(fromHeader.count(simple) == 1,
              simple + " from the golden is included by the umbrella");
    }
}

void testFoodBase() {
    check(spd::findClass(kFood) != nullptr, "registry resolves Food");
    const spd::Ref<food::Food> f = spd::makeRef<food::Food>();
    check(f->stackable, "Food is stackable");
    check(f->bones, "Food keeps bones=true");
    checkEq(static_cast<long long>(f->energy), 300,
            "Food energy defaults to Hunger.HUNGRY (300)");
    check(f->defaultAction().equals("EAT"), "Food default action is EAT");
    check(f->isIdentified(), "Food is always identified");
    check(!f->isUpgradable(), "Food is not upgradable");
    f->quantity(5);
    checkEq(f->value(), 50, "Food value is 10 * quantity");
    check(f->javaClassName() == std::string(kFood),
          "Food javaClassName is the binary name");
}

void testOne(const Golden& g) {
    const std::string ctx = g.binary;

    check(spd::findClass(g.binary.c_str()) != nullptr,
          ctx + ": registry resolves the binary name");

    spd::Bundlable* const raw = spd::newInstance(g.binary.c_str());
    check(raw != nullptr, ctx + ": newInstance");
    if (raw == nullptr) return;
    const spd::Ref<food::Food> item(static_cast<food::Food*>(raw));

    check(std::string(item->javaClassName()) == g.binary,
          ctx + ": javaClassName");
    check(item->isInstanceOf(kFood), ctx + ": isInstanceOf(Food)");
    check(item->messageClass() != nullptr &&
              std::string(item->messageClass()->name) == g.binary,
          ctx + ": messageClass name");

    // ---- data against the Java golden ----
    check(item->stackable == g.stackable, ctx + ": stackable");
    check(item->bones == g.bones, ctx + ": bones");
    check(item->unique == g.unique, ctx + ": unique");
    check(item->energy == g.energy, ctx + ": energy");
    checkEq(item->value(), g.value, ctx + ": value()");
    check(item->isIdentified(), ctx + ": isIdentified()");
    check(!item->isUpgradable(), ctx + ": isUpgradable() is false");

    // ---- name ----
    spd::String text;
    const bool found = spdn::messages::Messages::lookup(
        spd::String(g.nameKey.c_str()), &text);
    check(found, ctx + ": name key exists in the baked messages");
    if (found) {
        check(text.equals(g.name.c_str()), ctx + ": name text at " + g.nameKey);
        check(item->name().equals(g.name.c_str()), ctx + ": item name");
    }

    // ---- Bundle round trip ----
    spd::Bundle saved;
    item->storeInBundle(saved);
    const std::vector<std::string> wantKeys = {
        "quantity", "level", "levelKnown", "cursed", "cursedKnown", "kept_lost"};
    check(saved.getKeys() == wantKeys,
          ctx + ": save key order is Item's (Food adds no state)");

    saved.putString("__className", g.binary.c_str());
    spd::Bundle parent;
    parent.putBundle("it", saved);
    spd::Bundlable* const raw2 = parent.get("it");
    check(raw2 != nullptr, ctx + ": Bundle.get restores through the registry");
    if (raw2 != nullptr) {
        const spd::Ref<food::Food> restored(static_cast<food::Food*>(raw2));
        check(std::string(restored->javaClassName()) == g.binary,
              ctx + ": restored class");
        check(restored->energy == g.energy, ctx + ": restored energy");
        checkEq(restored->value(), g.value, ctx + ": restored value()");
    }
}

}  // namespace

int main() {
    // spd_core is a STATIC library: an object file with no referenced symbol
    // is never linked, and the generated TU holds only static registration
    // objects. Constructing one generated class pulls the TU into the link so
    // every SPD_REGISTER_CLASS in it runs.
    {
        food::ChargrilledMeat linkAnchor;
        (void)linkAnchor;
    }

    testFoodBase();

    const std::vector<Golden> golden = loadGolden();
    checkEq(static_cast<long long>(golden.size()), 4, "golden has 4 food items");
    testGeneratedSetMatchesGolden(golden);
    for (const Golden& g : golden) {
        testOne(g);
    }

    if (g_failures == 0) {
        std::printf("test_generated_food: all %d checks passed\n", g_checks);
        return 0;
    }
    std::fprintf(stderr, "test_generated_food: %d of %d checks FAILED\n",
                 g_failures, g_checks);
    return 1;
}
