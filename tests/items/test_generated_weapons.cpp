// Golden test for the generated melee weapons
// (src/game/.../items/weapon/melee/generated_melee_weapons.generated.h).
//
// WHAT THIS PINS, for every generated weapon:
//   * registry resolution by JVM BINARY name -- the exact string a save file
//     stores. This family has no nested classes, so every binary name here is
//     a top-level dotted name; the '$' convention itself is pinned by
//     tests/items/test_nested_registry.cpp.
//   * tier, min(lvl), max(lvl), STRReq(lvl), STRReq() and value() against
//     tests/items/weapon_golden.txt, which was produced by a Java program
//     running the REAL weapon classes (tests/items/java/GenItemGolden.java).
//   * the Messages name key: the item's name() equals the text stored under
//     the key the Java class would look up (items.weapon.melee.<class>.name).
//   * a Bundle round trip: the save key order is exactly Item+Weapon's (the
//     generated classes add no save state), the registry restores the same
//     class from the saved __className, and the restored object keeps its
//     stats.
//   * the umbrella header forwards to every generated weapon's header, and
//     that class set equals the golden's: a newly generated weapon that is
//     not in the golden fails the test.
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
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/MeleeWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/generated_melee_weapons.generated.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace melee = spdn::items::weapon::melee;

const char* const kMeleeWeapon =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.MeleeWeapon";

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
    int tier = 0, min0 = 0, min3 = 0, max0 = 0, max1 = 0, max5 = 0;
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
    const std::string path =
        std::string(SPD_SOURCE_DIR) + "/tests/items/weapon_golden.txt";
    std::istringstream in(readFile(path));
    std::vector<Golden> out;
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;
        const std::vector<std::string> parts = split(line, '\t');
        if (parts.size() < 3 || parts[0] != "weapon") continue;
        Golden g;
        g.binary = parts[1];
        const std::vector<std::string> fields(parts.begin() + 2, parts.end());
        g.tier = intField(fields, "tier", g.binary);
        g.min0 = intField(fields, "min0", g.binary);
        g.min3 = intField(fields, "min3", g.binary);
        g.max0 = intField(fields, "max0", g.binary);
        g.max1 = intField(fields, "max1", g.binary);
        g.max5 = intField(fields, "max5", g.binary);
        g.strreq0 = intField(fields, "strreq0", g.binary);
        g.strreq = intField(fields, "strreq", g.binary);
        g.value = intField(fields, "value", g.binary);
        g.nameKey = strField(fields, "namekey", g.binary);
        g.name = strField(fields, "name", g.binary);
        out.push_back(g);
    }
    return out;
}

// The eight melee weapons that used to be declared in
// generated_melee_weapons.generated.h. That header is an umbrella now, so the
// list is explicit here and weapon_golden.txt stays the numeric oracle.
const char* const kGeneratedWeaponNames[] = {
    "BattleAxe", "Cudgel", "Gauntlet", "Glaive",
    "Gloves", "HandAxe", "WarHammer", "WarScythe"};

const char* const kMeleePackage =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.";

std::string umbrellaText() {
    const std::string path = std::string(SPD_SOURCE_DIR) +
        "/src/game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/"
        "melee/generated_melee_weapons.generated.h";
    return readFile(path);
}

void testGeneratedSetMatchesGolden(const std::vector<Golden>& golden) {
    std::set<std::string> fromGolden;
    for (const Golden& g : golden) fromGolden.insert(g.binary);

    const std::string umbrella = umbrellaText();
    std::set<std::string> fromHeaders;
    for (const char* name : kGeneratedWeaponNames) {
        check(umbrella.find(std::string("items/weapon/melee/") + name + ".h") !=
                  std::string::npos,
              std::string("umbrella forwards to ") + name + ".h");
        fromHeaders.insert(std::string(kMeleePackage) + name);
    }
    checkEq(static_cast<long long>(fromHeaders.size()), 8,
            "eight melee weapons are hand-ported");
    check(fromGolden == fromHeaders,
          "golden set equals the hand-ported melee weapon class set");
}

void testOne(const Golden& g) {
    const std::string ctx = g.binary;

    check(spd::findClass(g.binary.c_str()) != nullptr,
          ctx + ": registry resolves the binary name");

    spd::Bundlable* const raw = spd::newInstance(g.binary.c_str());
    check(raw != nullptr, ctx + ": newInstance");
    if (raw == nullptr) return;
    const spd::Ref<melee::MeleeWeapon> weapon(
        static_cast<melee::MeleeWeapon*>(raw));

    check(std::string(weapon->javaClassName()) == g.binary,
          ctx + ": javaClassName");
    check(weapon->isInstanceOf(kMeleeWeapon),
          ctx + ": isInstanceOf(MeleeWeapon)");
    check(weapon->messageClass() != nullptr &&
              std::string(weapon->messageClass()->name) == g.binary,
          ctx + ": messageClass name");

    // ---- stats against the Java golden ----
    checkEq(weapon->tier, g.tier, ctx + ": tier");
    checkEq(weapon->min(0), g.min0, ctx + ": min(0)");
    checkEq(weapon->min(3), g.min3, ctx + ": min(3)");
    checkEq(weapon->max(0), g.max0, ctx + ": max(0)");
    checkEq(weapon->max(1), g.max1, ctx + ": max(1)");
    checkEq(weapon->max(5), g.max5, ctx + ": max(5)");
    checkEq(weapon->STRReq(0), g.strreq0, ctx + ": STRReq(0)");
    checkEq(weapon->STRReq(), g.strreq, ctx + ": STRReq()");
    checkEq(weapon->value(), g.value, ctx + ": value()");

    // ---- name key: the Java key resolves to the same text ----
    spd::String text;
    const bool found = spdn::messages::Messages::lookup(
        spd::String(g.nameKey.c_str()), &text);
    check(found, ctx + ": name key exists in the baked messages");
    if (found) {
        check(text.equals(g.name.c_str()), ctx + ": name text at " + g.nameKey);
        check(weapon->name().equals(g.name.c_str()), ctx + ": weapon name");
    }

    // ---- Bundle round trip ----
    spd::Bundle saved;
    weapon->storeInBundle(saved);
    const std::vector<std::string> wantKeys = {
        "quantity",           "level",              "levelKnown",
        "cursed",             "cursedKnown",        "kept_lost",
        "uses_left_to_id",    "available_uses",     "enchant_hardened",
        "curse_infusion_bonus", "mastery_potion_bonus", "augment"};
    check(saved.getKeys() == wantKeys,
          ctx + ": save key order is Item+Weapon's (no new state)");

    saved.putString("__className", g.binary.c_str());
    spd::Bundle parent;
    parent.putBundle("it", saved);
    spd::Bundlable* const raw2 = parent.get("it");
    check(raw2 != nullptr, ctx + ": Bundle.get restores through the registry");
    if (raw2 != nullptr) {
        const spd::Ref<melee::MeleeWeapon> restored(
            static_cast<melee::MeleeWeapon*>(raw2));
        check(std::string(restored->javaClassName()) == g.binary,
              ctx + ": restored class");
        checkEq(restored->tier, g.tier, ctx + ": restored tier");
        checkEq(restored->max(5), g.max5, ctx + ": restored max(5)");
    }
}

}  // namespace

int main() {
    // spd_core is a STATIC library: an object file with no referenced symbol
    // is never linked, and the generated TU holds only static registration
    // objects. Constructing one generated class pulls the TU into the link so
    // every SPD_REGISTER_CLASS in it runs (the same hazard
    // gen_class_registry solves with bundleRegistryLinkAnchor).
    {
        melee::BattleAxe linkAnchor;
        (void)linkAnchor;
    }

    const std::vector<Golden> golden = loadGolden();
    checkEq(static_cast<long long>(golden.size()), 8,
            "golden has 8 weapons");
    testGeneratedSetMatchesGolden(golden);
    for (const Golden& g : golden) {
        testOne(g);
    }

    if (g_failures == 0) {
        std::printf("test_generated_weapons: all %d checks passed\n", g_checks);
        return 0;
    }
    std::fprintf(stderr, "test_generated_weapons: %d of %d checks FAILED\n",
                 g_failures, g_checks);
    return 1;
}
