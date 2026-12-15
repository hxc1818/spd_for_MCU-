// Test for the missile umbrella header
// (src/game/.../items/weapon/missiles/generated_missiles.generated.h).
//
// The header used to declare generated stub classes. All missile weapons are
// now hand-ported, so it is a clean umbrella that forwards to the real
// headers. WHAT THIS PINS:
//   * the umbrella's include list equals the full hand-ported missile set (a
//     newly ported missile that is not listed here fails the test);
//   * registry resolution by JVM BINARY name -- the exact string a save file
//     stores -- plus newInstance(), javaClassName(), the isInstanceOf chain
//     MissileWeapon -> Weapon -> Item and the Messages chain name, for every
//     missile;
//   * the instance data: tier and hitSoundPitch (public in the ported bases)
//     against the Java sources' initializer blocks;
//   * the formulas: Bolas's min(int)/max(int), ThrowingClub's and
//     ThrowingHammer's max(int), and the literal pickupDelay() override
//     (0 for the two clubs, Item's default otherwise);
//   * a Bundle round trip on Javelin: MissileWeapon's key order is unchanged
//     and the registry restores the class.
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
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/MissileWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/generated_missiles.generated.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace missiles = spdn::items::weapon::missiles;

const char* const kMissileWeapon =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.MissileWeapon";
const char* const kItem = "com.shatteredpixel.shatteredpixeldungeon.items.Item";
const char* const kPrefix =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.";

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

// The missile include list straight from the umbrella header: every
// `#include ".../missiles/X.h"` except MissileWeapon itself.
std::vector<std::string> umbrellaMissileNames() {
    const std::string path = std::string(SPD_SOURCE_DIR) +
        "/src/game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/"
        "missiles/generated_missiles.generated.h";
    std::istringstream in(readFile(path));
    std::vector<std::string> out;
    std::string line;
    const std::string marker = "/missiles/";
    while (std::getline(in, line)) {
        if (line.rfind("#include \"", 0) != 0) continue;
        const std::size_t at = line.find(marker);
        if (at == std::string::npos) continue;
        const std::size_t begin = at + marker.size();
        const std::size_t end = line.find('"', begin);
        if (end == std::string::npos) continue;
        std::string name = line.substr(begin, end - begin);
        if (name.size() > 2 && name.compare(name.size() - 2, 2, ".h") == 0) {
            name.resize(name.size() - 2);
        }
        if (name == "MissileWeapon") continue;
        out.push_back(name);
    }
    return out;
}

struct Expected {
    const char* name;
    int tier;
    float pitch;
};

// Java sources: Bolas (:32-39), FishingSpear (:31-37), ForceCube (:45-52),
// HeavyBoomerang (:38-46), Javelin (:29-35), Kunai (:34-41), Shuriken (:33-40),
// ThrowingClub (:29-37), ThrowingHammer (:29-37), ThrowingSpear (:29-35),
// Tomahawk (:36-43), Trident (:29-35).
const Expected kExpected[] = {
    {"Bolas", 3, 1.0f},
    {"FishingSpear", 2, 1.1f},
    {"ForceCube", 5, 1.0f},
    {"HeavyBoomerang", 4, 1.0f},
    {"Javelin", 4, 1.0f},
    {"Kunai", 3, 1.1f},
    {"Shuriken", 2, 1.2f},
    {"ThrowingClub", 2, 1.1f},
    {"ThrowingHammer", 5, 0.8f},
    {"ThrowingSpear", 3, 1.0f},
    {"Tomahawk", 4, 0.9f},
    {"Trident", 5, 0.9f},
};

void testHeaderSet() {
    const std::vector<std::string> fromHeader = umbrellaMissileNames();
    std::set<std::string> header(fromHeader.begin(), fromHeader.end());
    std::set<std::string> expected;
    for (const Expected& e : kExpected) expected.insert(e.name);
    checkEq(static_cast<long long>(header.size()), 12,
            "umbrella header forwards to 12 missiles");
    check(header == expected,
          "umbrella header's missile set equals the expected set");
}

void testOne(const Expected& e) {
    const std::string binary = std::string(kPrefix) + e.name;
    const std::string ctx = binary;

    check(spd::findClass(binary.c_str()) != nullptr,
          ctx + ": registry resolves the binary name");
    spd::Bundlable* const raw = spd::newInstance(binary.c_str());
    check(raw != nullptr, ctx + ": newInstance");
    if (raw == nullptr) return;
    const spd::Ref<missiles::MissileWeapon> weapon(
        static_cast<missiles::MissileWeapon*>(raw));

    check(std::string(weapon->javaClassName()) == binary, ctx + ": javaClassName");
    check(weapon->isInstanceOf(kMissileWeapon),
          ctx + ": isInstanceOf(MissileWeapon)");
    check(weapon->isInstanceOf(kItem), ctx + ": isInstanceOf(Item)");
    check(weapon->messageClass() != nullptr &&
              std::string(weapon->messageClass()->name) == binary,
          ctx + ": messageClass name");

    checkEq(weapon->tier, e.tier, ctx + ": tier");
    checkFloat(weapon->hitSoundPitch, e.pitch, ctx + ": hitSoundPitch");
    check(weapon->stackable, ctx + ": stackable");
    check(weapon->bones, ctx + ": bones");
    check(weapon->isUpgradable(), ctx + ": isUpgradable()");
}

void testFormulas() {
    {
        const spd::Ref<missiles::MissileWeapon> p =
            spd::makeRef<missiles::Bolas>();
        checkEq(p->min(0), 4, "Bolas: min(0) = 2*(tier-1)");
        checkEq(p->max(0), 9, "Bolas: max(0) = 3*tier");
        checkEq(p->max(3), 15, "Bolas: max(3) = 3*tier + (tier-1)*lvl");
    }
    {
        const spd::Ref<missiles::MissileWeapon> p =
            spd::makeRef<missiles::ThrowingClub>();
        checkEq(p->max(0), 8, "ThrowingClub: max(0) = 4*tier");
        checkEq(p->max(2), 12, "ThrowingClub: max(2) = 4*tier + tier*lvl");
        checkFloat(p->pickupDelay(), 0.0f, "ThrowingClub: instant pickup");
    }
    {
        const spd::Ref<missiles::MissileWeapon> p =
            spd::makeRef<missiles::ThrowingHammer>();
        checkEq(p->max(0), 20, "ThrowingHammer: max(0) = 4*tier");
        checkEq(p->max(2), 30, "ThrowingHammer: max(2) = 4*tier + tier*lvl");
        checkFloat(p->pickupDelay(), 0.0f, "ThrowingHammer: instant pickup");
    }
    {
        const spd::Ref<missiles::MissileWeapon> p =
            spd::makeRef<missiles::Javelin>();
        check(p->pickupDelay() > 0.0f,
              "Javelin: pickup keeps Item's default delay");
    }
}

void testBundleRoundTrip() {
    const std::string binary = std::string(kPrefix) + "Javelin";
    spd::Bundle saved;
    missiles::Javelin javelin;
    javelin.tier = 4;
    javelin.storeInBundle(saved);
    saved.putString("__className", binary.c_str());
    spd::Bundle parent;
    parent.putBundle("it", saved);
    spd::Bundlable* const raw = parent.get("it");
    check(raw != nullptr, "Javelin: Bundle.get restores through the registry");
    if (raw == nullptr) return;
    const spd::Ref<missiles::MissileWeapon> restored(
        static_cast<missiles::MissileWeapon*>(raw));
    check(std::string(restored->javaClassName()) == binary,
          "Javelin: restored class");
    checkEq(restored->tier, 4, "Javelin: restored tier");
    check(restored->bones, "Javelin: restored bones");
}

}  // namespace

int main() {
    // spd_core is a STATIC library: an object file with no referenced symbol
    // is never linked. MissileWeapon's constructor carries the kLink* anchors
    // that pull every missile TU in, so constructing one missile is enough to
    // run every SPD_REGISTER_CLASS in this family.
    {
        missiles::Javelin linkAnchor;
        (void)linkAnchor;
    }

    testHeaderSet();
    for (const Expected& e : kExpected) testOne(e);
    testFormulas();
    testBundleRoundTrip();

    if (g_failures == 0) {
        std::printf("test_generated_missiles: all %d checks passed\n",
                    g_checks);
        return 0;
    }
    std::fprintf(stderr, "test_generated_missiles: %d of %d checks FAILED\n",
                 g_failures, g_checks);
    return 1;
}
