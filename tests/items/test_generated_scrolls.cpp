// Golden test for the scroll family (src/game/.../items/scrolls/ScrollOf*.h).
// The family is fully hand-ported now, so generated_scrolls.generated.{h,cpp}
// no longer exists; the class list below is the hand-ported set.
//
// WHAT THIS PINS, for every scroll in the golden:
//   * registry resolution by JVM BINARY name -- the exact string a save file
//     stores.
//   * stackable, bones, unique and the talent factors from the Java
//     initializer, and value()/energyVal() from the class's own formula
//     against tests/items/scroll_golden.txt, produced by the REAL Java scroll
//     classes (tests/items/java/com/goldenitems/GenScrollGolden.java).
//   * the Messages name key before and after identification: the unknown
//     rune name (Scroll's handler==null branch) and the real name (Scroll's
//     isKnown() branch, reached through anonymize() exactly as in Java).
//   * a Bundle round trip: the save key order is Item's (Scroll adds none),
//     the registry restores the class from __className.
//   * '$' registry resolution through the nested Scroll$PlaceHolder.
//   - the READ action and default action.
//   * the hand-ported class list equals the golden's.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cmath>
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
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/Scroll.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfLullaby.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfRage.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfRetribution.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfTerror.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace scrolls = spdn::items::scrolls;

const char* const kScroll =
    "com.shatteredpixel.shatteredpixeldungeon.items.scrolls.Scroll";
const char* const kPlaceHolder =
    "com.shatteredpixel.shatteredpixeldungeon.items.scrolls.Scroll$PlaceHolder";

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

void checkFloat(float got, float want, const std::string& what) {
    ++g_checks;
    if (std::fabs(got - want) > 1e-6f) {
        std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what.c_str(),
                     static_cast<double>(got), static_cast<double>(want));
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
    float talentFactor = 0.0f;
    float talentChance = 0.0f;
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

float floatField(const std::vector<std::string>& fields, const char* key,
                 const std::string& binary) {
    return std::strtof(field(fields, key, binary).c_str(), nullptr);
}

std::vector<Golden> loadGolden() {
    const std::string path = std::string(SPD_SOURCE_DIR) +
        "/tests/items/scroll_golden.txt";
    std::istringstream in(readFile(path));
    std::vector<Golden> out;
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;
        const std::vector<std::string> parts = split(line, '\t');
        if (parts.size() < 3 || parts[0] != "scroll") continue;
        Golden g;
        g.binary = parts[1];
        const std::vector<std::string> fields(parts.begin() + 2, parts.end());
        g.stackable = field(fields, "stackable", g.binary) == "true";
        g.bones = field(fields, "bones", g.binary) == "true";
        g.unique = field(fields, "unique", g.binary) == "true";
        g.talentFactor = floatField(fields, "talentFactor", g.binary);
        g.talentChance = floatField(fields, "talentChance", g.binary);
        g.value = intField(fields, "value", g.binary);
        g.energyVal = intField(fields, "energyVal", g.binary);
        g.nameKey = field(fields, "namekey", g.binary);
        g.unknown = unescape(field(fields, "unknown", g.binary));
        g.name = unescape(field(fields, "name", g.binary));
        out.push_back(g);
    }
    return out;
}

// The hand-ported class list: every concrete scroll the golden covers is a
// hand-written class now, so "every generated scroll" is this list, not a
// generated file's contents. It is kept next to the golden on purpose: a
// scroll that disappears from either side fails the set comparison below.
std::vector<std::string> familyClassNames() {
    return {
        "ScrollOfLullaby",
        "ScrollOfRage",
        "ScrollOfRetribution",
        "ScrollOfTerror",
    };
}

const char* const kScrollPackage =
    "com.shatteredpixel.shatteredpixeldungeon.items.scrolls.";

void testGeneratedSetMatchesGolden(const std::vector<Golden>& golden) {
    std::set<std::string> fromGolden;
    for (const Golden& g : golden) fromGolden.insert(g.binary);

    std::set<std::string> fromHeader;
    for (const std::string& name : familyClassNames()) {
        fromHeader.insert(kScrollPackage + name);
    }
    checkEq(static_cast<long long>(fromHeader.size()), 4,
            "the scroll family declares 4 scrolls");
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
    const spd::Ref<scrolls::Scroll> scroll(
        static_cast<scrolls::Scroll*>(raw));

    check(std::string(scroll->javaClassName()) == g.binary,
          ctx + ": javaClassName");
    check(scroll->isInstanceOf(kScroll), ctx + ": isInstanceOf(Scroll)");
    check(scroll->messageClass() != nullptr &&
              std::string(scroll->messageClass()->name) == g.binary,
          ctx + ": messageClass name");

    // ---- data against the Java golden ----
    check(scroll->stackable == g.stackable, ctx + ": stackable");
    check(scroll->bones == g.bones, ctx + ": bones");
    check(scroll->unique == g.unique, ctx + ": unique");
    checkFloat(scroll->talentFactor, g.talentFactor, ctx + ": talentFactor");
    checkFloat(scroll->talentChance, g.talentChance, ctx + ": talentChance");
    check(!scroll->isUpgradable(), ctx + ": isUpgradable() is false");

    // ---- actions: Item's DROP/THROW plus Scroll's READ -----------------
    {
        const spd::ArrayList<spd::String> actions = scroll->actions(nullptr);
        checkEq(actions.size(), 3, ctx + ": actions() has 3 entries");
        if (actions.size() == 3) {
            check(actions.get(2).equals("READ"), ctx + ": actions() adds READ");
        }
        check(scroll->defaultAction().equals("READ"),
              ctx + ": default action is READ");
    }

    // ---- name key: unknown rune, then the real name ---------------------
    check(scroll->name().equals(g.unknown.c_str()),
          ctx + ": unknown name is the rune text");
    check(!scroll->isKnown(), ctx + ": starts unknown");
    scroll->anonymize();
    check(scroll->isKnown(), ctx + ": anonymize() makes it known");
    check(scroll->isIdentified(), ctx + ": isIdentified() follows isKnown()");

    spd::String text;
    const bool found = spdn::messages::Messages::lookup(
        spd::String(g.nameKey.c_str()), &text);
    check(found, ctx + ": name key exists in the baked messages");
    if (found) {
        check(text.equals(g.name.c_str()), ctx + ": name text at " + g.nameKey);
        check(scroll->name().equals(g.name.c_str()), ctx + ": scroll name");
    }
    checkEq(scroll->value(), g.value, ctx + ": value()");
    checkEq(scroll->energyVal(), g.energyVal, ctx + ": energyVal()");

    // ---- Bundle round trip ----
    spd::Bundle saved;
    scroll->storeInBundle(saved);
    const std::vector<std::string> wantKeys = {
        "quantity", "level", "levelKnown", "cursed", "cursedKnown", "kept_lost"};
    check(saved.getKeys() == wantKeys,
          ctx + ": save key order is Item's (Scroll adds no state)");

    saved.putString("__className", g.binary.c_str());
    spd::Bundle parent;
    parent.putBundle("it", saved);
    spd::Bundlable* const raw2 = parent.get("it");
    check(raw2 != nullptr, ctx + ": Bundle.get restores through the registry");
    if (raw2 != nullptr) {
        const spd::Ref<scrolls::Scroll> restored(
            static_cast<scrolls::Scroll*>(raw2));
        check(std::string(restored->javaClassName()) == g.binary,
              ctx + ": restored class");
        check(restored->stackable, ctx + ": restored stackable");
        restored->anonymize();
        checkEq(restored->value(), g.value, ctx + ": restored value()");
    }
}

// The nested '$' class the registry must also know.
void testPlaceHolder() {
    check(spd::findClass(kPlaceHolder) != nullptr,
          "registry resolves Scroll$PlaceHolder");
    spd::Bundlable* const raw = spd::newInstance(kPlaceHolder);
    check(raw != nullptr, "newInstance(Scroll$PlaceHolder)");
    if (raw == nullptr) return;
    const spd::Ref<scrolls::Scroll> holder(
        static_cast<scrolls::Scroll::PlaceHolder*>(raw));
    check(std::string(holder->javaClassName()) == kPlaceHolder,
          "PlaceHolder javaClassName is the '$' binary name");
    check(holder->isInstanceOf(kScroll),
          "PlaceHolder isInstanceOf(Scroll)");
    check(holder->messageClass() != nullptr &&
              std::string(holder->messageClass()->name) == kPlaceHolder,
          "PlaceHolder messageClass name");
    check(holder->info().empty(), "PlaceHolder info() is empty");
    holder->doRead();  // Java's empty override, safe to call.
}

}  // namespace

int main() {
    // spd_core is a STATIC library: an object file with no referenced symbol
    // is never linked, and each scroll's TU holds only static registration
    // objects. Constructing one of each pulls every scroll TU into the link
    // so every SPD_REGISTER_CLASS runs.
    {
        scrolls::ScrollOfLullaby lullaby;
        scrolls::ScrollOfRage rage;
        scrolls::ScrollOfRetribution retribution;
        scrolls::ScrollOfTerror terror;
        (void)lullaby;
        (void)rage;
        (void)retribution;
        (void)terror;
    }

    const std::vector<Golden> golden = loadGolden();
    checkEq(static_cast<long long>(golden.size()), 4,
            "golden has 4 scrolls");
    testGeneratedSetMatchesGolden(golden);
    for (const Golden& g : golden) {
        testOne(g);
    }
    testPlaceHolder();

    if (g_failures == 0) {
        std::printf("test_generated_scrolls: all %d checks passed\n",
                    g_checks);
        return 0;
    }
    std::fprintf(stderr, "test_generated_scrolls: %d of %d checks FAILED\n",
                 g_failures, g_checks);
    return 1;
}
