// Golden test for the generated rings
// (src/game/.../items/rings/generated_rings.generated.h).
//
// WHAT THIS PINS, for every generated ring:
//   * registry resolution by JVM BINARY name -- the exact string a save file
//     stores.
//   * stackable/bones/unique, value() at +0 / +3 / cursed+3, and
//     soloBonus()/soloBuffedBonus() at those levels, against
//     tests/items/ring_golden.txt produced by the REAL Java ring classes
//     (tests/items/java/com/goldenitems/GenRingGolden.java).
//   * the nested buff class identity: the golden's '$' binary name resolves in
//     the registry, isInstanceOf(Ring$RingBuff), and a restored buff with no
//     outer ring answers level() == 0 (the documented explicit-outer-pointer
//     behaviour).
//   * the Messages name before and after identification: the unknown gem name
//     (Ring's handler==null branch) and the real name (reached through
//     anonymize() exactly as in Java).
//   * a Bundle round trip: Item's keys plus Ring's `levels_to_ID`, in order,
//     and the registry restores the class from __className.
//   * the Ring base's own arithmetic (value, soloBonus, the buff() seam).
//   * every ring in the golden is declared by the umbrella header (all
//     twelve rings are hand-ported now, the golden pins the eight that were
//     generated when it was produced).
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
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/Ring.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/generated_rings.generated.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace rings = spdn::items::rings;

const char* const kRing =
    "com.shatteredpixel.shatteredpixeldungeon.items.rings.Ring";
const char* const kRingBuff =
    "com.shatteredpixel.shatteredpixeldungeon.items.rings.Ring$RingBuff";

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
    std::string buffClass;
    std::string buffSimple;
    int value0 = 0;
    int value3 = 0;
    int cursedValue3 = 0;
    int solo0 = 0;
    int solo3 = 0;
    int soloBuffed0 = 0;
    int soloBuffed3 = 0;
    int cursedSolo3 = 0;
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
        "/tests/items/ring_golden.txt";
    std::istringstream in(readFile(path));
    std::vector<Golden> out;
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;
        const std::vector<std::string> parts = split(line, '\t');
        if (parts.size() < 3 || parts[0] != "ring") continue;
        Golden g;
        g.binary = parts[1];
        const std::vector<std::string> fields(parts.begin() + 2, parts.end());
        g.stackable = field(fields, "stackable", g.binary) == "true";
        g.bones = field(fields, "bones", g.binary) == "true";
        g.unique = field(fields, "unique", g.binary) == "true";
        g.buffClass = field(fields, "buffclass", g.binary);
        g.buffSimple = field(fields, "buff", g.binary);
        g.value0 = intField(fields, "value0", g.binary);
        g.value3 = intField(fields, "value3", g.binary);
        g.cursedValue3 = intField(fields, "cursedvalue3", g.binary);
        g.solo0 = intField(fields, "solo0", g.binary);
        g.solo3 = intField(fields, "solo3", g.binary);
        g.soloBuffed0 = intField(fields, "solobuffed0", g.binary);
        g.soloBuffed3 = intField(fields, "solobuffed3", g.binary);
        g.cursedSolo3 = intField(fields, "cursedsolo3", g.binary);
        g.nameKey = field(fields, "namekey", g.binary);
        g.name = unescape(field(fields, "name", g.binary));
        out.push_back(g);
    }
    return out;
}

// The ring list from the umbrella header: each hand-ported ring is one quoted
// include of the form
//   #include "game/.../items/rings/RingOf<Name>.h"
// and the simple class name returned is the full "RingOf<Name>", matching the
// golden's binary names (nested buff classes are checked through the golden's
// buffclass field).
std::vector<std::string> umbrellaRingNames() {
    const std::string path = std::string(SPD_SOURCE_DIR) +
        "/src/game/com/shatteredpixel/shatteredpixeldungeon/items/rings/"
        "generated_rings.generated.h";
    std::istringstream in(readFile(path));
    std::vector<std::string> out;
    std::string line;
    const std::string prefix =
        "#include \"game/com/shatteredpixel/shatteredpixeldungeon/items/rings/"
        "RingOf";
    while (std::getline(in, line)) {
        if (line.rfind(prefix, 0) != 0) continue;
        const std::size_t end = line.find(".h\"", prefix.size());
        if (end == std::string::npos) continue;
        out.push_back("RingOf" +
                      line.substr(prefix.size(), end - prefix.size()));
    }
    return out;
}

const char* const kRingPackage =
    "com.shatteredpixel.shatteredpixeldungeon.items.rings.";

void testGeneratedSetMatchesGolden(const std::vector<Golden>& golden) {
    std::set<std::string> fromGolden;
    for (const Golden& g : golden) fromGolden.insert(g.binary);

    std::set<std::string> fromHeader;
    for (const std::string& name : umbrellaRingNames()) {
        fromHeader.insert(kRingPackage + name);
    }
    checkEq(static_cast<long long>(fromHeader.size()), 12,
            "umbrella header includes 12 rings");
    bool goldenCovered = true;
    for (const std::string& name : fromGolden) {
        if (fromHeader.count(name) == 0) goldenCovered = false;
    }
    check(goldenCovered,
          "every golden ring is declared by the umbrella header");
}

void testRingBase() {
    check(spd::findClass(kRing) != nullptr, "registry resolves Ring");
    const spd::Ref<rings::Ring> r = spd::makeRef<rings::Ring>();
    check(!r->stackable, "Ring is not stackable");
    // EquipableItem's initializer sets bones = true; Ring inherits it.
    check(r->bones, "Ring keeps EquipableItem's bones=true");
    check(r->buff() == nullptr, "Ring::buff() is the null glyph seam");
    checkEq(r->value(), 75, "Ring value at +0 is 75");
    r->levelKnown = true;
    r->level(2);
    checkEq(r->value(), 225, "Ring value at +2 is 75*(2+1)");
    r->cursed = true;
    r->cursedKnown = true;
    checkEq(r->value(), 111, "cursed Ring value at +2 is (75/2)*3");
    checkEq(r->soloBonus(), 0, "cursed soloBonus at +2 is min(0, 0)");
    checkEq(r->soloBuffedBonus(), 0,
            "cursed soloBuffedBonus at +2 is min(0, 0)");
    r->cursed = false;
    checkEq(r->soloBonus(), 3, "soloBonus at +2 is level+1");
    checkEq(r->soloBuffedBonus(), 3, "soloBuffedBonus at +2 is level+1");

    // The unknown name comes from Ring.class's gem text, not the subclass's.
    const spd::Ref<rings::Ring> fresh = spd::makeRef<rings::Ring>();
    spd::String gem;
    check(spdn::messages::Messages::lookup(
              spd::String("items.rings.ring.garnet"), &gem),
          "the garnet gem text exists");
    check(fresh->name().equals(gem.c_str()),
          "an unknown ring is named by its gem");
}

void testOne(const Golden& g) {
    const std::string ctx = g.binary;

    check(spd::findClass(g.binary.c_str()) != nullptr,
          ctx + ": registry resolves the binary name");

    spd::Bundlable* const raw = spd::newInstance(g.binary.c_str());
    check(raw != nullptr, ctx + ": newInstance");
    if (raw == nullptr) return;
    const spd::Ref<rings::Ring> ring(static_cast<rings::Ring*>(raw));

    check(std::string(ring->javaClassName()) == g.binary, ctx + ": javaClassName");
    check(ring->isInstanceOf(kRing), ctx + ": isInstanceOf(Ring)");
    check(ring->messageClass() != nullptr &&
              std::string(ring->messageClass()->name) == g.binary,
          ctx + ": messageClass name");

    // ---- data against the Java golden ----
    check(ring->stackable == g.stackable, ctx + ": stackable");
    check(ring->bones == g.bones, ctx + ": bones");
    check(ring->unique == g.unique, ctx + ": unique");
    checkEq(ring->value(), g.value0, ctx + ": value() at +0");
    checkEq(ring->soloBonus(), g.solo0, ctx + ": soloBonus() at +0");
    checkEq(ring->soloBuffedBonus(), g.soloBuffed0,
            ctx + ": soloBuffedBonus() at +0");
    ring->levelKnown = true;
    ring->level(3);
    checkEq(ring->value(), g.value3, ctx + ": value() at +3");
    checkEq(ring->soloBonus(), g.solo3, ctx + ": soloBonus() at +3");
    checkEq(ring->soloBuffedBonus(), g.soloBuffed3,
            ctx + ": soloBuffedBonus() at +3");
    ring->cursed = true;
    ring->cursedKnown = true;
    checkEq(ring->value(), g.cursedValue3, ctx + ": cursed value() at +3");
    checkEq(ring->soloBonus(), g.cursedSolo3, ctx + ": cursed soloBonus()");

    // ---- the nested buff identity ('$' binary name) ----
    check(spd::findClass(g.buffClass.c_str()) != nullptr,
          ctx + ": registry resolves the nested buff " + g.buffClass);
    spd::Bundlable* const rawBuff = spd::newInstance(g.buffClass.c_str());
    check(rawBuff != nullptr, ctx + ": newInstance(buff)");
    if (rawBuff != nullptr) {
        const spd::Ref<spdn::actors::buffs::Buff> buff(
            static_cast<spdn::actors::buffs::Buff*>(rawBuff));
        check(std::string(buff->javaClassName()) == g.buffClass,
              ctx + ": buff javaClassName is the '$' name");
        check(buff->isInstanceOf(kRingBuff),
              ctx + ": buff isInstanceOf(Ring$RingBuff)");
        check(buff->messageClass() != nullptr &&
                  std::string(buff->messageClass()->name) == g.buffClass,
              ctx + ": buff messageClass name");
        // The explicit outer pointer starts null: no ring to ask.
        checkEq(static_cast<rings::Ring::RingBuff*>(buff.get())->level(), 0,
                ctx + ": unattached buff level() is 0");
    }

    // ---- name: unknown gem, then the real name ----
    const spd::Ref<rings::Ring> fresh =
        spd::Ref<rings::Ring>(static_cast<rings::Ring*>(
            spd::newInstance(g.binary.c_str())));
    check(fresh != nullptr, ctx + ": second instance");
    if (fresh != nullptr) {
        spd::String gemText;
        check(spdn::messages::Messages::lookup(
                  spd::String("items.rings.ring.garnet"), &gemText),
              ctx + ": gem text exists");
        check(fresh->name().equals(gemText.c_str()),
              ctx + ": unknown name is the gem text");
        fresh->anonymize();
        check(fresh->isKnown(), ctx + ": anonymize() makes it known");
        spd::String text;
        const bool found = spdn::messages::Messages::lookup(
            spd::String(g.nameKey.c_str()), &text);
        check(found, ctx + ": name key exists in the baked messages");
        if (found) {
            check(text.equals(g.name.c_str()),
                  ctx + ": name text at " + g.nameKey);
            check(fresh->name().equals(g.name.c_str()), ctx + ": ring name");
        }
    }

    // ---- Bundle round trip (on a fresh instance: the golden fields above
    // are then still the defaults) ----
    const spd::Ref<rings::Ring> bundleSource(
        static_cast<rings::Ring*>(spd::newInstance(g.binary.c_str())));
    check(bundleSource != nullptr, ctx + ": bundle source instance");
    spd::Bundle saved;
    if (bundleSource != nullptr) bundleSource->storeInBundle(saved);
    const std::vector<std::string> wantKeys = {
        "quantity", "level", "levelKnown", "cursed", "cursedKnown",
        "kept_lost", "levels_to_ID"};
    check(saved.getKeys() == wantKeys,
          ctx + ": save keys are Item's plus levels_to_ID");

    saved.putString("__className", g.binary.c_str());
    spd::Bundle parent;
    parent.putBundle("it", saved);
    spd::Bundlable* const raw2 = parent.get("it");
    check(raw2 != nullptr, ctx + ": Bundle.get restores through the registry");
    if (raw2 != nullptr) {
        const spd::Ref<rings::Ring> restored(static_cast<rings::Ring*>(raw2));
        check(std::string(restored->javaClassName()) == g.binary,
              ctx + ": restored class");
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
        rings::RingOfAccuracy linkAnchor;
        (void)linkAnchor;
    }

    testRingBase();

    const std::vector<Golden> golden = loadGolden();
    checkEq(static_cast<long long>(golden.size()), 8, "golden has 8 rings");
    testGeneratedSetMatchesGolden(golden);
    for (const Golden& g : golden) {
        testOne(g);
    }

    if (g_failures == 0) {
        std::printf("test_generated_rings: all %d checks passed\n", g_checks);
        return 0;
    }
    std::fprintf(stderr, "test_generated_rings: %d of %d checks FAILED\n",
                 g_failures, g_checks);
    return 1;
}
