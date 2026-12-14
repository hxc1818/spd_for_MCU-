// Golden test for the generated wands
// (src/game/.../items/wands/generated_wands.generated.h).
//
// WHAT THIS PINS, for every generated wand:
//   * registry resolution by JVM BINARY name -- the exact string a save file
//     stores.
//   * max/current charges and the collision-properties bitmask from the Java
//     initializer, value() at +0 / +3 / cursed+3, and min()/max() for the
//     DamageWand subclasses, against tests/items/wand_golden.txt produced by
//     the REAL Java wand classes
//     (tests/items/java/com/goldenitems/GenWandGolden.java).
//   * the Messages name key and text.
//   * a Bundle round trip: Item's keys plus Wand's seven, in Java's order,
//     and the registry restores the class from __className.
//   * the Wand base's charge arithmetic (gainCharge, updateLevel), value(),
//     the ZAP default action and the nested Wand$PlaceHolder ('$' name,
//     isSimilar against a Wand but not another Item).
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
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/Food.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/DamageWand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/Wand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/generated_wands.generated.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace wands = spdn::items::wands;

const char* const kWand =
    "com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand";
const char* const kDamageWand =
    "com.shatteredpixel.shatteredpixeldungeon.items.wands.DamageWand";
const char* const kPlaceHolder =
    "com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand$PlaceHolder";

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
    int maxCharges = 0;
    int curCharges = 0;
    int collision = 0;
    int value0 = 0;
    int value3 = 0;
    int cursedValue3 = 0;
    std::string min0;
    std::string min3;
    std::string max0;
    std::string max3;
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
        "/tests/items/wand_golden.txt";
    std::istringstream in(readFile(path));
    std::vector<Golden> out;
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;
        const std::vector<std::string> parts = split(line, '\t');
        if (parts.size() < 3 || parts[0] != "wand") continue;
        Golden g;
        g.binary = parts[1];
        const std::vector<std::string> fields(parts.begin() + 2, parts.end());
        g.maxCharges = intField(fields, "maxcharges", g.binary);
        g.curCharges = intField(fields, "curcharges", g.binary);
        g.collision = intField(fields, "collision", g.binary);
        g.value0 = intField(fields, "value0", g.binary);
        g.value3 = intField(fields, "value3", g.binary);
        g.cursedValue3 = intField(fields, "cursedvalue3", g.binary);
        g.min0 = field(fields, "min0", g.binary);
        g.min3 = field(fields, "min3", g.binary);
        g.max0 = field(fields, "max0", g.binary);
        g.max3 = field(fields, "max3", g.binary);
        g.nameKey = field(fields, "namekey", g.binary);
        g.name = unescape(field(fields, "name", g.binary));
        out.push_back(g);
    }
    return out;
}

// The class list straight from the generated header, so "every generated
// wand" is the file's own definition, not a second hand-kept list.
std::vector<std::string> generatedClassNames() {
    const std::string path = std::string(SPD_SOURCE_DIR) +
        "/src/game/com/shatteredpixel/shatteredpixeldungeon/items/wands/"
        "generated_wands.generated.h";
    std::istringstream in(readFile(path));
    std::vector<std::string> out;
    std::string line;
    const std::string prefix = "class ";
    while (std::getline(in, line)) {
        if (line.rfind(prefix, 0) != 0) continue;
        std::size_t pos = line.find(" : public Wand {");
        if (pos == std::string::npos) pos = line.find(" : public DamageWand {");
        if (pos == std::string::npos) continue;
        out.push_back(line.substr(prefix.size(), pos - prefix.size()));
    }
    return out;
}

const char* const kWandPackage =
    "com.shatteredpixel.shatteredpixeldungeon.items.wands.";

void testGeneratedSetMatchesGolden(const std::vector<Golden>& golden) {
    std::set<std::string> fromGolden;
    for (const Golden& g : golden) fromGolden.insert(g.binary);

    std::set<std::string> fromHeader;
    for (const std::string& name : generatedClassNames()) {
        fromHeader.insert(kWandPackage + name);
    }
    checkEq(static_cast<long long>(fromHeader.size()), 4,
            "generated header declares 4 wands");
    check(fromGolden == fromHeader,
          "golden set equals the generated header's class set");
}

void testWandBase() {
    check(spd::findClass(kWand) != nullptr, "registry resolves Wand");
    const spd::Ref<wands::Wand> w = spd::makeRef<wands::Wand>();
    checkEq(w->initialCharges(), 2, "Wand::initialCharges() is 2");
    checkEq(w->maxCharges, 2, "Wand starts with 2 max charges");
    checkEq(w->curCharges, 2, "Wand starts fully charged");
    check(w->defaultAction().equals("ZAP"), "Wand default action is ZAP");
    check(w->bones, "Wand keeps bones=true");
    check(w->usesTargeting, "Wand uses targeting");

    w->level(3);
    checkEq(w->maxCharges, 5, "updateLevel() grows max charges with level");
    checkEq(w->curCharges, 2, "updateLevel() never raises current charges");

    w->curCharges = 0;
    w->partialCharge = 0.0f;
    w->gainCharge(0.5f);
    checkEq(w->curCharges, 0, "gainCharge keeps a sub-charge partial");
    check(w->partialCharge == 0.5f, "gainCharge accumulates the fraction");
    w->gainCharge(0.5f);
    checkEq(w->curCharges, 1, "gainCharge converts a full partial to a charge");
    check(w->partialCharge == 0.0f, "the full partial is consumed");
    w->gainCharge(10.0f);
    checkEq(w->curCharges, 5, "gainCharge caps at max charges");

    w->levelKnown = true;
    checkEq(w->value(), 75 * 4, "Wand value at +3 is 75*(3+1)");
    w->cursed = true;
    w->cursedKnown = true;
    checkEq(w->value(), 37 * 4, "cursed Wand value at +3 is (75/2)*4");

    // collisionProperties(int) is the public accessor of the protected field.
    checkEq(w->collisionProperties(0), spdn::mechanics::Ballistica::MAGIC_BOLT,
            "the Wand collision default is Ballistica.MAGIC_BOLT");
}

void testPlaceHolder() {
    check(spd::findClass(kPlaceHolder) != nullptr,
          "registry resolves Wand$PlaceHolder");
    spd::Bundlable* const raw = spd::newInstance(kPlaceHolder);
    check(raw != nullptr, "newInstance(Wand$PlaceHolder)");
    if (raw == nullptr) return;
    const spd::Ref<wands::Wand> holder(static_cast<wands::Wand::PlaceHolder*>(raw));
    check(std::string(holder->javaClassName()) == kPlaceHolder,
          "PlaceHolder javaClassName is the '$' binary name");
    check(holder->isInstanceOf(kWand), "PlaceHolder isInstanceOf(Wand)");
    check(holder->info().empty(), "PlaceHolder info() is empty");

    const spd::Ref<wands::Wand> real = spd::makeRef<wands::WandOfFrost>();
    check(holder->isSimilar(*real), "PlaceHolder isSimilar(WandOfFrost)");
    const spd::Ref<spdn::items::food::Food> notAWand =
        spd::makeRef<spdn::items::food::Food>();
    check(!holder->isSimilar(*notAWand), "PlaceHolder is not similar to Food");
}

void testOne(const Golden& g) {
    const std::string ctx = g.binary;

    check(spd::findClass(g.binary.c_str()) != nullptr,
          ctx + ": registry resolves the binary name");

    spd::Bundlable* const raw = spd::newInstance(g.binary.c_str());
    check(raw != nullptr, ctx + ": newInstance");
    if (raw == nullptr) return;
    const spd::Ref<wands::Wand> wand(static_cast<wands::Wand*>(raw));

    check(std::string(wand->javaClassName()) == g.binary, ctx + ": javaClassName");
    check(wand->isInstanceOf(kWand), ctx + ": isInstanceOf(Wand)");
    check(wand->messageClass() != nullptr &&
              std::string(wand->messageClass()->name) == g.binary,
          ctx + ": messageClass name");

    // ---- data against the Java golden ----
    checkEq(wand->maxCharges, g.maxCharges, ctx + ": max charges");
    checkEq(wand->curCharges, g.curCharges, ctx + ": current charges");
    checkEq(wand->collisionProperties(0), g.collision,
            ctx + ": collision properties");
    checkEq(wand->value(), g.value0, ctx + ": value() at +0");
    wand->levelKnown = true;
    wand->level(3);
    checkEq(wand->value(), g.value3, ctx + ": value() at +3");
    wand->cursed = true;
    wand->cursedKnown = true;
    checkEq(wand->value(), g.cursedValue3, ctx + ": cursed value() at +3");

    // ---- damage formulas (DamageWand subclasses only) ----
    if (wand->isInstanceOf(kDamageWand)) {
        wands::DamageWand* const dmg = static_cast<wands::DamageWand*>(wand.get());
        checkEq(dmg->min(0), std::atoi(g.min0.c_str()), ctx + ": min(0)");
        checkEq(dmg->min(3), std::atoi(g.min3.c_str()), ctx + ": min(3)");
        checkEq(dmg->max(0), std::atoi(g.max0.c_str()), ctx + ": max(0)");
        checkEq(dmg->max(3), std::atoi(g.max3.c_str()), ctx + ": max(3)");
        checkEq(dmg->min(), dmg->min(wand->buffedLvl()), ctx + ": min() delegates");
        checkEq(dmg->max(), dmg->max(wand->buffedLvl()), ctx + ": max() delegates");
    } else {
        check(g.min0 == "na", ctx + ": non-damage wand has no min() golden");
    }

    // ---- name ----
    spd::String text;
    const bool found = spdn::messages::Messages::lookup(
        spd::String(g.nameKey.c_str()), &text);
    check(found, ctx + ": name key exists in the baked messages");
    if (found) {
        check(text.equals(g.name.c_str()), ctx + ": name text at " + g.nameKey);
        check(wand->name().equals(g.name.c_str()), ctx + ": wand name");
    }

    // ---- Bundle round trip (on a fresh instance: the golden fields above
    // are then still the defaults) ----
    const spd::Ref<wands::Wand> bundleSource(
        static_cast<wands::Wand*>(spd::newInstance(g.binary.c_str())));
    check(bundleSource != nullptr, ctx + ": bundle source instance");
    spd::Bundle saved;
    if (bundleSource != nullptr) bundleSource->storeInBundle(saved);
    const std::vector<std::string> wantKeys = {
        "quantity", "level", "levelKnown", "cursed", "cursedKnown", "kept_lost",
        "uses_left_to_id", "available_uses", "curCharges", "curChargeKnown",
        "partialCharge", "curse_infusion_bonus", "resin_bonus"};
    check(saved.getKeys() == wantKeys,
          ctx + ": save keys are Item's plus Wand's seven");

    saved.putString("__className", g.binary.c_str());
    spd::Bundle parent;
    parent.putBundle("it", saved);
    spd::Bundlable* const raw2 = parent.get("it");
    check(raw2 != nullptr, ctx + ": Bundle.get restores through the registry");
    if (raw2 != nullptr) {
        const spd::Ref<wands::Wand> restored(static_cast<wands::Wand*>(raw2));
        check(std::string(restored->javaClassName()) == g.binary,
              ctx + ": restored class");
        checkEq(restored->maxCharges, g.maxCharges,
                ctx + ": restored max charges");
        checkEq(restored->value(), g.value0, ctx + ": restored value()");
    }
}

}  // namespace

int main() {
    // spd_core is a STATIC library: an object file with no referenced symbol
    // is never linked, and the generated TU holds only static registration
    // objects. Constructing one generated class pulls the TU into the link so
    // every SPD_REGISTER_CLASS in it runs.
    {
        wands::WandOfFrost linkAnchor;
        (void)linkAnchor;
    }

    testWandBase();
    testPlaceHolder();

    const std::vector<Golden> golden = loadGolden();
    checkEq(static_cast<long long>(golden.size()), 4, "golden has 4 wands");
    testGeneratedSetMatchesGolden(golden);
    for (const Golden& g : golden) {
        testOne(g);
    }

    if (g_failures == 0) {
        std::printf("test_generated_wands: all %d checks passed\n", g_checks);
        return 0;
    }
    std::fprintf(stderr, "test_generated_wands: %d of %d checks FAILED\n",
                 g_failures, g_checks);
    return 1;
}
