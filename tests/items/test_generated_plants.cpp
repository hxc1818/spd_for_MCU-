// Golden test for the generated plants and their nested seeds
// (src/game/.../plants/generated_plants.generated.h).
//
// WHAT THIS PINS, for every generated plant and seed:
//   * registry resolution by JVM BINARY name, including the '$' NESTED names
//     (`...plants.Firebloom$Seed`) -- the exact string a save file stores.
//   * the outer plant's int image and the seed's bones/stackable/value/
//     energyVal against tests/items/plant_golden.txt, produced by the REAL
//     Java plant classes (tests/items/java/com/goldenitems/GenPlantGolden.java).
//   * the class-literal mapping: Seed.desc() resolves text through
//     plantClass's MessageClass chain, so the golden desc text proves
//     `plantClass = Firebloom.class` became the right plant identity, and
//     Seed.name() proves the seed's own '$' chain.
//   * a Bundle round trip for both: the plant saves only "pos" (Plant's own
//     key), the seed saves exactly Item's keys, and the registry restores the
//     same classes from __className.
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
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Plant.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/generated_plants.generated.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace plants = spdn::plants;

const char* const kPlant =
    "com.shatteredpixel.shatteredpixeldungeon.plants.Plant";
const char* const kPlantSeed =
    "com.shatteredpixel.shatteredpixeldungeon.plants.Plant$Seed";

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

struct PlantGolden {
    std::string binary;
    int image = 0;
    std::string seed;
};

struct SeedGolden {
    std::string binary;
    std::string plant;
    bool bones = false;
    bool stackable = false;
    int value = 0;
    int energyVal = 0;
    std::string nameKey;
    std::string name;
    std::string desc;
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

void loadGolden(std::vector<PlantGolden>& plantOut,
                std::vector<SeedGolden>& seedOut) {
    const std::string path = std::string(SPD_SOURCE_DIR) +
        "/tests/items/plant_golden.txt";
    std::istringstream in(readFile(path));
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;
        const std::vector<std::string> parts = split(line, '\t');
        if (parts.size() < 3) continue;
        const std::vector<std::string> fields(parts.begin() + 2, parts.end());
        if (parts[0] == "plant") {
            PlantGolden g;
            g.binary = parts[1];
            g.image = intField(fields, "image", g.binary);
            g.seed = field(fields, "seed", g.binary);
            plantOut.push_back(g);
        } else if (parts[0] == "seed") {
            SeedGolden g;
            g.binary = parts[1];
            g.plant = field(fields, "plant", g.binary);
            g.bones = field(fields, "bones", g.binary) == "true";
            g.stackable = field(fields, "stackable", g.binary) == "true";
            g.value = intField(fields, "value", g.binary);
            g.energyVal = intField(fields, "energyVal", g.binary);
            g.nameKey = field(fields, "namekey", g.binary);
            g.name = unescape(field(fields, "name", g.binary));
            g.desc = unescape(field(fields, "desc", g.binary));
            seedOut.push_back(g);
        }
    }
}

// The class list straight from the generated header. Outer classes are
// unindented; nested ones sit one tab in and are named Outer$Nested like the
// JVM binary name.
void generatedClassNames(std::vector<std::string>& plantOut,
                         std::vector<std::string>& seedOut) {
    const std::string path = std::string(SPD_SOURCE_DIR) +
        "/src/game/com/shatteredpixel/shatteredpixeldungeon/plants/"
        "generated_plants.generated.h";
    std::istringstream in(readFile(path));
    std::string line;
    std::string outer;
    const std::string marker = " : public Plant {";
    const std::string seedMarker = " : public Plant::Seed {";
    while (std::getline(in, line)) {
        const std::size_t lead = line.find_first_not_of('\t');
        if (lead == std::string::npos) continue;
        const std::string trimmed = line.substr(lead);
        if (trimmed.rfind("class ", 0) != 0) continue;
        const std::size_t nameStart = 6;
        const std::size_t nameEnd = trimmed.find(' ', nameStart);
        if (nameEnd == std::string::npos) continue;
        const std::string name = trimmed.substr(nameStart, nameEnd - nameStart);
        if (lead == 0 && trimmed.find(marker) != std::string::npos) {
            outer = name;
            plantOut.push_back(name);
        } else if (lead > 0 && outer.empty() == false &&
                   trimmed.find(seedMarker) != std::string::npos) {
            seedOut.push_back(outer + "$" + name);
        }
    }
}

const char* const kPlantPackage =
    "com.shatteredpixel.shatteredpixeldungeon.plants.";

void testGeneratedSetMatchesGolden(const std::vector<PlantGolden>& plants,
                                   const std::vector<SeedGolden>& seeds) {
    std::set<std::string> goldenPlants;
    for (const PlantGolden& g : plants) goldenPlants.insert(g.binary);
    std::set<std::string> goldenSeeds;
    for (const SeedGolden& g : seeds) goldenSeeds.insert(g.binary);

    std::vector<std::string> headerPlants;
    std::vector<std::string> headerSeeds;
    generatedClassNames(headerPlants, headerSeeds);
    std::set<std::string> fromHeaderPlants;
    for (const std::string& name : headerPlants) {
        fromHeaderPlants.insert(kPlantPackage + name);
    }
    std::set<std::string> fromHeaderSeeds;
    for (const std::string& name : headerSeeds) {
        fromHeaderSeeds.insert(kPlantPackage + name);
    }
    checkEq(static_cast<long long>(fromHeaderPlants.size()), 9,
            "generated header declares 9 plants");
    checkEq(static_cast<long long>(fromHeaderSeeds.size()), 9,
            "generated header declares 9 nested seeds");
    check(goldenPlants == fromHeaderPlants,
          "plant golden set equals the generated header's class set");
    check(goldenSeeds == fromHeaderSeeds,
          "seed golden set equals the generated header's nested class set");
}

void testPlant(const PlantGolden& g) {
    const std::string ctx = g.binary;
    check(spd::findClass(g.binary.c_str()) != nullptr,
          ctx + ": registry resolves the binary name");
    spd::Bundlable* const raw = spd::newInstance(g.binary.c_str());
    check(raw != nullptr, ctx + ": newInstance");
    if (raw == nullptr) return;
    const spd::Ref<plants::Plant> plant(static_cast<plants::Plant*>(raw));

    check(std::string(plant->javaClassName()) == g.binary, ctx + ": javaClassName");
    check(plant->isInstanceOf(kPlant), ctx + ": isInstanceOf(Plant)");
    check(plant->messageClass() != nullptr &&
              std::string(plant->messageClass()->name) == g.binary,
          ctx + ": messageClass name");
    checkEq(plant->image, g.image, ctx + ": image from the initializer");

    // Plant's own save format is one key.
    plant->pos = 7;
    spd::Bundle saved;
    plant->storeInBundle(saved);
    check(saved.getKeys() == std::vector<std::string>{"pos"},
          ctx + ": save key order is Plant's");
    saved.putString("__className", g.binary.c_str());
    spd::Bundle parent;
    parent.putBundle("p", saved);
    spd::Bundlable* const raw2 = parent.get("p");
    check(raw2 != nullptr, ctx + ": Bundle.get restores through the registry");
    if (raw2 != nullptr) {
        const spd::Ref<plants::Plant> restored(
            static_cast<plants::Plant*>(raw2));
        check(std::string(restored->javaClassName()) == g.binary,
              ctx + ": restored class");
        checkEq(restored->pos, 7, ctx + ": restored pos");
    }
}

void testSeed(const SeedGolden& g) {
    const std::string ctx = g.binary;
    check(spd::findClass(g.binary.c_str()) != nullptr,
          ctx + ": registry resolves the '$' binary name");
    spd::Bundlable* const raw = spd::newInstance(g.binary.c_str());
    check(raw != nullptr, ctx + ": newInstance");
    if (raw == nullptr) return;
    const spd::Ref<plants::Plant::Seed> seed(
        static_cast<plants::Plant::Seed*>(raw));

    check(std::string(seed->javaClassName()) == g.binary, ctx + ": javaClassName");
    check(seed->isInstanceOf(kPlantSeed), ctx + ": isInstanceOf(Plant$Seed)");
    check(seed->messageClass() != nullptr &&
              std::string(seed->messageClass()->name) == g.binary,
          ctx + ": messageClass name");
    check(seed->bones == g.bones, ctx + ": bones");
    check(seed->stackable == g.stackable, ctx + ": stackable");
    checkEq(seed->value(), g.value, ctx + ": value()");
    checkEq(seed->energyVal(), g.energyVal, ctx + ": energyVal()");

    // name() walks the seed's own '$' chain.
    spd::String text;
    const bool found = spdn::messages::Messages::lookup(
        spd::String(g.nameKey.c_str()), &text);
    check(found, ctx + ": name key exists in the baked messages");
    if (found) {
        check(text.equals(g.name.c_str()), ctx + ": name text at " + g.nameKey);
        check(seed->name().equals(g.name.c_str()), ctx + ": seed name");
    }
    // desc() walks plantClass's chain: the class-literal mapping.
    check(seed->desc().equals(g.desc.c_str()), ctx + ": seed desc via plantClass");

    // The seed adds no save state of its own.
    spd::Bundle saved;
    seed->storeInBundle(saved);
    const std::vector<std::string> wantKeys = {
        "quantity", "level", "levelKnown", "cursed", "cursedKnown", "kept_lost"};
    check(saved.getKeys() == wantKeys,
          ctx + ": save key order is Item's (no new state)");
    saved.putString("__className", g.binary.c_str());
    spd::Bundle parent;
    parent.putBundle("s", saved);
    spd::Bundlable* const raw2 = parent.get("s");
    check(raw2 != nullptr, ctx + ": Bundle.get restores through the registry");
    if (raw2 != nullptr) {
        const spd::Ref<plants::Plant::Seed> restored(
            static_cast<plants::Plant::Seed*>(raw2));
        check(std::string(restored->javaClassName()) == g.binary,
              ctx + ": restored class");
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
        plants::Stormvine linkAnchor;
        (void)linkAnchor;
    }

    std::vector<PlantGolden> plantGolden;
    std::vector<SeedGolden> seedGolden;
    loadGolden(plantGolden, seedGolden);
    checkEq(static_cast<long long>(plantGolden.size()), 9, "golden has 9 plants");
    checkEq(static_cast<long long>(seedGolden.size()), 9, "golden has 9 seeds");
    testGeneratedSetMatchesGolden(plantGolden, seedGolden);
    for (const PlantGolden& g : plantGolden) {
        testPlant(g);
    }
    for (const SeedGolden& g : seedGolden) {
        testSeed(g);
    }

    if (g_failures == 0) {
        std::printf("test_generated_plants: all %d checks passed\n", g_checks);
        return 0;
    }
    std::fprintf(stderr, "test_generated_plants: %d of %d checks FAILED\n",
                 g_failures, g_checks);
    return 1;
}
