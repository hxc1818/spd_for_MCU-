// Golden-style test for the twelve hand-ported plants and their nested seeds
// (src/game/.../plants/*.h, ported from the SPN v4.0.3 Java tree).
//
// WHAT THIS PINS, for every plant and seed:
//   * registry resolution by JVM BINARY name, including the '$' nested names
//     (`...plants.Earthroot$Seed`) -- the exact string a save file stores;
//   * the identity seams: javaClassName(), messageClass() (with the full Java
//     superclass chain) and isInstanceOf() against the base class;
//   * the instance initializer: the plant's int image, the seed's
//     bones/unique/stackable/value/energyVal;
//   * the seed -> plant wiring: Plant.Seed.couch() instantiates the plant the
//     seed's initializer named.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/generated_plants.generated.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace plants = spdn::plants;

const char* const kPlant =
    "com.shatteredpixel.shatteredpixeldungeon.plants.Plant";
const char* const kPlantSeed =
    "com.shatteredpixel.shatteredpixeldungeon.plants.Plant$Seed";
const char* const kItem =
    "com.shatteredpixel.shatteredpixeldungeon.items.Item";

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

struct PlantCase {
    const char* binary;
    int image;
};

struct SeedCase {
    const char* binary;
    const char* plant;
    bool bones;
    bool unique;
    int value;
    int energyVal;
    // Optional Messages key for the seed's own "name"; null = covered by
    // tests/items/test_generated_plants.cpp's golden instead.
    const char* nameKey;
};

const PlantCase kPlants[] = {
    {"com.shatteredpixel.shatteredpixeldungeon.plants.BlandfruitBush", 12},
    {"com.shatteredpixel.shatteredpixeldungeon.plants.Blindweed", 11},
    {"com.shatteredpixel.shatteredpixeldungeon.plants.Earthroot", 8},
    {"com.shatteredpixel.shatteredpixeldungeon.plants.Fadeleaf", 10},
    {"com.shatteredpixel.shatteredpixeldungeon.plants.Firebloom", 1},
    {"com.shatteredpixel.shatteredpixeldungeon.plants.Icecap", 4},
    {"com.shatteredpixel.shatteredpixeldungeon.plants.Mageroyal", 7},
    {"com.shatteredpixel.shatteredpixeldungeon.plants.Rotberry", 0},
    {"com.shatteredpixel.shatteredpixeldungeon.plants.Sorrowmoss", 6},
    {"com.shatteredpixel.shatteredpixeldungeon.plants.Starflower", 9},
    {"com.shatteredpixel.shatteredpixeldungeon.plants.Stormvine", 5},
    {"com.shatteredpixel.shatteredpixeldungeon.plants.Swiftthistle", 2},
};

const SeedCase kSeeds[] = {
    {"com.shatteredpixel.shatteredpixeldungeon.plants.BlandfruitBush$Seed",
     "com.shatteredpixel.shatteredpixeldungeon.plants.BlandfruitBush", false,
     false, 10, 2, nullptr},
    {"com.shatteredpixel.shatteredpixeldungeon.plants.Blindweed$Seed",
     "com.shatteredpixel.shatteredpixeldungeon.plants.Blindweed", false, false,
     10, 2, nullptr},
    {"com.shatteredpixel.shatteredpixeldungeon.plants.Earthroot$Seed",
     "com.shatteredpixel.shatteredpixeldungeon.plants.Earthroot", true, false,
     10, 2, "plants.earthroot$seed.name"},
    {"com.shatteredpixel.shatteredpixeldungeon.plants.Fadeleaf$Seed",
     "com.shatteredpixel.shatteredpixeldungeon.plants.Fadeleaf", false, false,
     10, 2, nullptr},
    {"com.shatteredpixel.shatteredpixeldungeon.plants.Firebloom$Seed",
     "com.shatteredpixel.shatteredpixeldungeon.plants.Firebloom", false, false,
     10, 2, nullptr},
    {"com.shatteredpixel.shatteredpixeldungeon.plants.Icecap$Seed",
     "com.shatteredpixel.shatteredpixeldungeon.plants.Icecap", false, false, 10,
     2, nullptr},
    {"com.shatteredpixel.shatteredpixeldungeon.plants.Mageroyal$Seed",
     "com.shatteredpixel.shatteredpixeldungeon.plants.Mageroyal", false, false,
     10, 2, nullptr},
    {"com.shatteredpixel.shatteredpixeldungeon.plants.Rotberry$Seed",
     "com.shatteredpixel.shatteredpixeldungeon.plants.Rotberry", false, true,
     30, 3, "plants.rotberry$seed.name"},
    {"com.shatteredpixel.shatteredpixeldungeon.plants.Sorrowmoss$Seed",
     "com.shatteredpixel.shatteredpixeldungeon.plants.Sorrowmoss", false, false,
     10, 2, nullptr},
    {"com.shatteredpixel.shatteredpixeldungeon.plants.Starflower$Seed",
     "com.shatteredpixel.shatteredpixeldungeon.plants.Starflower", false, false,
     30, 3, nullptr},
    {"com.shatteredpixel.shatteredpixeldungeon.plants.Stormvine$Seed",
     "com.shatteredpixel.shatteredpixeldungeon.plants.Stormvine", false, false,
     10, 2, nullptr},
    {"com.shatteredpixel.shatteredpixeldungeon.plants.Swiftthistle$Seed",
     "com.shatteredpixel.shatteredpixeldungeon.plants.Swiftthistle", false,
     false, 10, 2, "plants.swiftthistle$seed.name"},
};

void testPlant(const PlantCase& g) {
    const std::string ctx = g.binary;
    check(spd::findClass(g.binary) != nullptr,
          ctx + ": registry resolves the binary name");
    spd::Bundlable* const raw = spd::newInstance(g.binary);
    check(raw != nullptr, ctx + ": newInstance");
    if (raw == nullptr) return;
    const spd::Ref<plants::Plant> plant(static_cast<plants::Plant*>(raw));

    check(std::string(plant->javaClassName()) == g.binary,
          ctx + ": javaClassName");
    check(plant->isInstanceOf(kPlant), ctx + ": isInstanceOf(Plant)");
    check(!plant->isInstanceOf(kItem), ctx + ": not an Item");
    check(plant->messageClass() != nullptr &&
              std::string(plant->messageClass()->name) == g.binary,
          ctx + ": messageClass name");
    check(plant->messageClass() != nullptr &&
              plant->messageClass()->superclass != nullptr &&
              std::string(plant->messageClass()->superclass->name) == kPlant,
          ctx + ": messageClass superclass is Plant");
    checkEq(plant->image, g.image, ctx + ": image from the initializer");
}

void testSeed(const SeedCase& g) {
    const std::string ctx = g.binary;
    check(spd::findClass(g.binary) != nullptr,
          ctx + ": registry resolves the '$' binary name");
    spd::Bundlable* const raw = spd::newInstance(g.binary);
    check(raw != nullptr, ctx + ": newInstance");
    if (raw == nullptr) return;
    const spd::Ref<plants::Plant::Seed> seed(
        static_cast<plants::Plant::Seed*>(raw));

    check(std::string(seed->javaClassName()) == g.binary,
          ctx + ": javaClassName");
    check(seed->isInstanceOf(kPlantSeed), ctx + ": isInstanceOf(Plant$Seed)");
    check(seed->isInstanceOf(kItem), ctx + ": isInstanceOf(Item)");
    check(seed->messageClass() != nullptr &&
              std::string(seed->messageClass()->name) == g.binary,
          ctx + ": messageClass name");
    check(seed->messageClass()->superclass != nullptr &&
              std::string(seed->messageClass()->superclass->name) ==
                  kPlantSeed,
          ctx + ": messageClass superclass is Plant$Seed");
    check(seed->messageClass()->superclass->superclass != nullptr &&
              std::string(
                  seed->messageClass()->superclass->superclass->name) == kItem,
          ctx + ": messageClass grandparent is Item");

    check(seed->stackable, ctx + ": stackable from Plant.Seed");
    check(seed->bones == g.bones, ctx + ": bones");
    check(seed->unique == g.unique, ctx + ": unique");
    checkEq(seed->value(), g.value, ctx + ": value()");
    checkEq(seed->energyVal(), g.energyVal, ctx + ": energyVal()");

    if (g.nameKey != nullptr) {
        spd::String text;
        const bool found =
            spdn::messages::Messages::lookup(spd::String(g.nameKey), &text);
        check(found, ctx + ": name key exists in the baked messages");
        if (found) {
            check(seed->name().equals(text.c_str()),
                  ctx + ": seed name at " + g.nameKey);
        }
    }

    // The class-literal mapping: the seed's initializer named its plant, and
    // couch() instantiates it through the registry. A null level skips
    // couch()'s Sample branch (the only level use).
    const spd::Ref<plants::Plant> grown = seed->couch(3, nullptr);
    check(grown != nullptr, ctx + ": couch returns a plant");
    if (grown != nullptr) {
        check(std::string(grown->javaClassName()) == g.plant,
              ctx + ": couch creates " + g.plant);
        checkEq(grown->pos, 3, ctx + ": couch sets pos");
    }
}

}  // namespace

int main() {
    // spd_core is a STATIC library: an object file with no referenced symbol
    // is never linked, and each plant TU holds its static registration
    // objects. Constructing one instance of every plant pulls all twelve TUs
    // into the link so every SPD_REGISTER_CLASS in them runs.
    {
        plants::BlandfruitBush p0;
        plants::Blindweed p1;
        plants::Earthroot p2;
        plants::Fadeleaf p3;
        plants::Firebloom p4;
        plants::Icecap p5;
        plants::Mageroyal p6;
        plants::Rotberry p7;
        plants::Sorrowmoss p8;
        plants::Starflower p9;
        plants::Stormvine p10;
        plants::Swiftthistle p11;
        (void)p0;
        (void)p1;
        (void)p2;
        (void)p3;
        (void)p4;
        (void)p5;
        (void)p6;
        (void)p7;
        (void)p8;
        (void)p9;
        (void)p10;
        (void)p11;
    }

    checkEq(static_cast<long long>(sizeof(kPlants) / sizeof(kPlants[0])), 12,
            "twelve plants are exercised");
    checkEq(static_cast<long long>(sizeof(kSeeds) / sizeof(kSeeds[0])), 12,
            "twelve seeds are exercised");

    for (const PlantCase& g : kPlants) {
        testPlant(g);
    }
    for (const SeedCase& g : kSeeds) {
        testSeed(g);
    }

    if (g_failures == 0) {
        std::printf("test_wave31_plants: all %d checks passed\n", g_checks);
        return 0;
    }
    std::fprintf(stderr, "test_wave31_plants: %d of %d checks FAILED\n",
                 g_failures, g_checks);
    return 1;
}
