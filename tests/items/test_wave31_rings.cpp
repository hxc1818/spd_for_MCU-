// Hand-port tests for the twelve concrete rings and their nested classes
// (src/game/.../items/rings/RingOf*.{h,cpp}).
//
// WHAT THIS PINS:
//   * the umbrella header (generated_rings.generated.h) still declares every
//     ring by including the twelve hand-ported headers;
//   * class identity for all twelve rings: javaClassName(), isInstanceOf(Ring
//     and itself) and messageClass()'s leaf name;
//   * buff() wiring: every ring returns its Java nested RingBuff (the '$'
//     binary name), which is itself a Ring$RingBuff;
//   * RingBuff's level()/buffedLvl() over the explicit outer-ring pointer
//     (unattached = 0, attached = soloBonus/soloBuffedBonus, cursed floor 0);
//   * the multiplier formulas' endpoints (bonus 0 is exactly 1, one positive
//     value per ring with a float tolerance);
//   * RingOfElements.RESISTS holding Java's entries (buffs, blobs, AntiMagic);
//   * the RingOfWealth CounterBuff trackers: revivePersists, count
//     arithmetic and the Bundle round trip of their "count" key;
//   * RingOfForce.BrawlersStance: the initializer, icon() NONE when inactive,
//     act(), and the "active"/"min_turns_left" save round trip.
//
// DELIBERATELY NOT INSTANTIATED THROUGH THE REGISTRY: the four rings that were
// not generated (Elements/Force/Might/Wealth) and their nested classes still
// have registry stub entries until tools/gen_class_registry.py is re-run, and
// duplicate-registration order between translation units is unspecified.
// findClass() is safe (it only reads the table); the objects are constructed
// with spd::makeRef<T>() instead.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/CounterBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/generated_rings.generated.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace rings = spdn::items::rings;
namespace buffs = spdn::actors::buffs;

const char* const kRing = "com.shatteredpixel.shatteredpixeldungeon.items.rings.Ring";
const char* const kRingBuff =
    "com.shatteredpixel.shatteredpixeldungeon.items.rings.Ring$RingBuff";
const char* const kCounterBuff =
    "com.shatteredpixel.shatteredpixeldungeon.actors.buffs.CounterBuff";
const char* const kBrawlers =
    "com.shatteredpixel.shatteredpixeldungeon.items.rings."
    "RingOfForce$BrawlersStance";
const char* const kTries =
    "com.shatteredpixel.shatteredpixeldungeon.items.rings."
    "RingOfWealth$TriesToDropTracker";
const char* const kDrops =
    "com.shatteredpixel.shatteredpixeldungeon.items.rings."
    "RingOfWealth$DropsToEquipTracker";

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

void checkNear(float got, float want, const std::string& what,
               float eps = 1e-4f) {
    ++g_checks;
    if (!(std::fabs(got - want) <= eps)) {
        std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what.c_str(),
                     static_cast<double>(got), static_cast<double>(want));
        ++g_failures;
    }
}

struct RingCase {
    const char* binary;
    const char* buffBinary;
};

const RingCase kRings[] = {
    {"com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfAccuracy",
     "com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfAccuracy$Accuracy"},
    {"com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfArcana",
     "com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfArcana$Arcana"},
    {"com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfElements",
     "com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfElements$Resistance"},
    {"com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfEnergy",
     "com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfEnergy$Energy"},
    {"com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfEvasion",
     "com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfEvasion$Evasion"},
    {"com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfForce",
     "com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfForce$Force"},
    {"com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfFuror",
     "com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfFuror$Furor"},
    {"com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfHaste",
     "com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfHaste$Haste"},
    {"com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfMight",
     "com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfMight$Might"},
    {"com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfSharpshooting",
     "com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfSharpshooting$Aim"},
    {"com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfTenacity",
     "com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfTenacity$Tenacity"},
    {"com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfWealth",
     "com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfWealth$Wealth"},
};

// Registry resolution only reads the table; no factory is invoked here (see
// the header note on the remaining stubs).
void testRegistryNames() {
    for (const RingCase& c : kRings) {
        check(spd::findClass(c.binary) != nullptr,
              std::string(c.binary) + ": registry resolves the ring");
        check(spd::findClass(c.buffBinary) != nullptr,
              std::string(c.buffBinary) + ": registry resolves the nested buff");
    }
    check(spd::findClass(kBrawlers) != nullptr,
          "registry resolves RingOfForce$BrawlersStance");
    check(spd::findClass(kTries) != nullptr,
          "registry resolves RingOfWealth$TriesToDropTracker");
    check(spd::findClass(kDrops) != nullptr,
          "registry resolves RingOfWealth$DropsToEquipTracker");
}

template <class T>
void checkOneRing(const spd::Ref<T>& ring, const RingCase& c) {
    const std::string ctx = c.binary;
    check(ring != nullptr, ctx + ": constructed");
    if (ring == nullptr) return;

    check(std::strcmp(ring->javaClassName(), c.binary) == 0,
          ctx + ": javaClassName");
    check(ring->isInstanceOf(kRing), ctx + ": isInstanceOf(Ring)");
    check(ring->isInstanceOf(c.binary), ctx + ": isInstanceOf(itself)");
    check(ring->messageClass() != nullptr &&
              std::strcmp(ring->messageClass()->name, c.binary) == 0,
          ctx + ": messageClass leaf name");

    const spd::Ref<buffs::Buff> buff = ring->buff();
    check(buff != nullptr, ctx + ": buff() is implemented");
    if (buff != nullptr) {
        check(std::strcmp(buff->javaClassName(), c.buffBinary) == 0,
              ctx + ": buff() returns the Java nested class");
        check(buff->isInstanceOf(kRingBuff),
              ctx + ": nested buff is a Ring$RingBuff");
        check(buff->messageClass() != nullptr &&
                  std::strcmp(buff->messageClass()->name, c.buffBinary) == 0,
              ctx + ": nested buff messageClass leaf name");
    }
}

void testRingIdentities() {
    checkOneRing(spd::makeRef<rings::RingOfAccuracy>(), kRings[0]);
    checkOneRing(spd::makeRef<rings::RingOfArcana>(), kRings[1]);
    checkOneRing(spd::makeRef<rings::RingOfElements>(), kRings[2]);
    checkOneRing(spd::makeRef<rings::RingOfEnergy>(), kRings[3]);
    checkOneRing(spd::makeRef<rings::RingOfEvasion>(), kRings[4]);
    checkOneRing(spd::makeRef<rings::RingOfForce>(), kRings[5]);
    checkOneRing(spd::makeRef<rings::RingOfFuror>(), kRings[6]);
    checkOneRing(spd::makeRef<rings::RingOfHaste>(), kRings[7]);
    checkOneRing(spd::makeRef<rings::RingOfMight>(), kRings[8]);
    checkOneRing(spd::makeRef<rings::RingOfSharpshooting>(), kRings[9]);
    checkOneRing(spd::makeRef<rings::RingOfTenacity>(), kRings[10]);
    checkOneRing(spd::makeRef<rings::RingOfWealth>(), kRings[11]);
}

void testBuffLevels() {
    const spd::Ref<rings::RingOfAccuracy> ring =
        spd::makeRef<rings::RingOfAccuracy>();
    const spd::Ref<rings::Ring::RingBuff> buff = ring->buff();
    checkEq(buff->level(), 0, "unattached Accuracy level() is 0");
    checkEq(buff->buffedLvl(), 0, "unattached Accuracy buffedLvl() is 0");

    buff->ring_ = ring.get();
    ring->level(2);
    checkEq(buff->level(), 3, "attached level() is soloBonus (lvl+1)");
    checkEq(buff->buffedLvl(), 3, "attached buffedLvl() is soloBuffedBonus");

    ring->cursed = true;
    checkEq(buff->level(), 0, "cursed level() is min(0, lvl-2)");
    checkEq(buff->buffedLvl(), 0, "cursed buffedLvl() is min(0, lvl-2)");
}

void testMultipliers() {
    checkNear(rings::RingOfAccuracy::accuracyMultiplier(0), 1.0f,
              "accuracyMultiplier(0)");
    checkNear(rings::RingOfAccuracy::accuracyMultiplier(1), 1.3f,
              "accuracyMultiplier(1)");
    checkNear(rings::RingOfArcana::enchantPowerMultiplier(0), 1.0f,
              "enchantPowerMultiplier(0)");
    checkNear(rings::RingOfArcana::enchantPowerMultiplier(1), 1.175f,
              "enchantPowerMultiplier(1)");
    checkNear(rings::RingOfEnergy::rechargeSpeedMultiplier(0), 1.0f,
              "rechargeSpeedMultiplier(0)");
    checkNear(rings::RingOfEnergy::rechargeSpeedMultiplier(1), 1.175f,
              "rechargeSpeedMultiplier(1)");
    checkNear(rings::RingOfEvasion::evasionMultiplier(0), 1.0f,
              "evasionMultiplier(0)");
    checkNear(rings::RingOfEvasion::evasionMultiplier(1), 1.125f,
              "evasionMultiplier(1)");
    checkNear(rings::RingOfFuror::attackSpeedMultiplier(0), 1.0f,
              "attackSpeedMultiplier(0)");
    checkNear(rings::RingOfFuror::attackSpeedMultiplier(1), 1.09051f,
              "attackSpeedMultiplier(1)");
    checkNear(rings::RingOfHaste::speedMultiplier(0), 1.0f,
              "speedMultiplier(0)");
    checkNear(rings::RingOfHaste::speedMultiplier(1), 1.15f,
              "speedMultiplier(1)");
    checkNear(rings::RingOfTenacity::maxDamageMultiplier(0), 1.0f,
              "maxDamageMultiplier(0)");
    checkNear(rings::RingOfTenacity::maxDamageMultiplier(1), 0.85f,
              "maxDamageMultiplier(1)");
    checkNear(rings::RingOfTenacity::effectiveDamageMultiplier(0, 0.5f), 1.0f,
              "effectiveDamageMultiplier(0, x) is 1");
    checkNear(rings::RingOfTenacity::effectiveDamageMultiplier(1, 0.0f), 1.0f,
              "effectiveDamageMultiplier(x, 0) is 1");
    checkNear(rings::RingOfTenacity::effectiveDamageMultiplier(1, 1.0f), 0.85f,
              "effectiveDamageMultiplier(1, 1)");
    checkEq(rings::RingOfSharpshooting::levelDamageBonus(3), 3,
            "levelDamageBonus scales 1:1");
    checkNear(rings::RingOfSharpshooting::durabilityMultiplier(0), 1.0f,
              "durabilityMultiplier(0)");
    checkNear(rings::RingOfSharpshooting::durabilityMultiplier(1), 1.25f,
              "durabilityMultiplier(1)");
    checkEq(rings::RingOfMight::strengthBonus(3), 3,
            "strengthBonus scales 1:1");
    checkNear(rings::RingOfMight::HTMultiplier(0), 1.0f, "HTMultiplier(0)");
    checkNear(rings::RingOfMight::HTMultiplier(1), 1.05f, "HTMultiplier(1)");
    checkNear(rings::RingOfWealth::dropChanceMultiplier(0), 1.0f,
              "dropChanceMultiplier(0)");
    checkNear(rings::RingOfWealth::dropChanceMultiplier(1), 1.2f,
              "dropChanceMultiplier(1)");
    checkNear(rings::RingOfElements::elementalPowerMultiplier(0), 1.0f,
              "elementalPowerMultiplier(0)");
    checkNear(rings::RingOfElements::elementalPowerMultiplier(1), 0.825f,
              "elementalPowerMultiplier(1)");
}

void testElementsResists() {
    const spd::ArrayList<spd::String>& resists =
        rings::RingOfElements::RESISTS();
    check(resists.size() >= 9,
          "RESISTS holds the seven buffs, two blobs and AntiMagic's entries");
    bool burning = false;
    bool toxicGas = false;
    for (const spd::String& name : resists) {
        if (name.equals(
                "com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Burning")) {
            burning = true;
        }
        if (name.equals(
                "com.shatteredpixel.shatteredpixeldungeon.actors.blobs.ToxicGas")) {
            toxicGas = true;
        }
    }
    check(burning, "RESISTS has Burning");
    check(toxicGas, "RESISTS has ToxicGas");
}

void testWealthTrackers() {
    const spd::Ref<rings::RingOfWealth::TriesToDropTracker> tracker =
        spd::makeRef<rings::RingOfWealth::TriesToDropTracker>();
    check(tracker->revivePersists, "TriesToDropTracker persists through revival");
    check(tracker->isInstanceOf(kCounterBuff),
          "TriesToDropTracker is a CounterBuff");
    check(std::strcmp(tracker->messageClass()->name, kTries) == 0,
          "TriesToDropTracker messageClass leaf name");
    tracker->countUp(3.5f);
    tracker->countDown(1.0f);
    checkNear(tracker->count(), 2.5f, "CounterBuff count arithmetic");

    spd::Bundle bundle;
    tracker->storeInBundle(bundle);
    check(bundle.contains("count"), "tracker saves its count key");
    const spd::Ref<rings::RingOfWealth::TriesToDropTracker> restored =
        spd::makeRef<rings::RingOfWealth::TriesToDropTracker>();
    restored->restoreFromBundle(bundle);
    checkNear(restored->count(), 2.5f, "tracker count round-trips");

    const spd::Ref<rings::RingOfWealth::DropsToEquipTracker> drops =
        spd::makeRef<rings::RingOfWealth::DropsToEquipTracker>();
    check(drops->revivePersists, "DropsToEquipTracker persists through revival");
    check(drops->isInstanceOf(kCounterBuff),
          "DropsToEquipTracker is a CounterBuff");
}

void testBrawlersStance() {
    const spd::Ref<rings::RingOfForce::BrawlersStance> stance =
        spd::makeRef<rings::RingOfForce::BrawlersStance>();
    check(stance->active, "BrawlersStance starts active");
    check(stance->announced, "BrawlersStance is announced");
    check(stance->type == buffs::Buff::buffType::POSITIVE,
          "BrawlersStance is a positive buff");
    check(stance->isInstanceOf(kBrawlers),
          "BrawlersStance isInstanceOf its binary name");
    check(std::strcmp(stance->messageClass()->name, kBrawlers) == 0,
          "BrawlersStance messageClass leaf name");
    check(stance->act(), "BrawlersStance act() returns true");

    stance->active = false;
    checkEq(stance->icon(), spdn::ui::BuffIndicator::NONE,
            "inactive BrawlersStance draws no icon");

    spd::Bundle bundle;
    stance->storeInBundle(bundle);
    check(bundle.contains("active"), "BrawlersStance saves active");
    check(bundle.contains("min_turns_left"),
          "BrawlersStance saves min_turns_left");
    const spd::Ref<rings::RingOfForce::BrawlersStance> restored =
        spd::makeRef<rings::RingOfForce::BrawlersStance>();
    restored->restoreFromBundle(bundle);
    check(!restored->active, "BrawlersStance active round-trips");
}

}  // namespace

int main() {
    testRegistryNames();
    testRingIdentities();
    testBuffLevels();
    testMultipliers();
    testElementsResists();
    testWealthTrackers();
    testBrawlersStance();

    if (g_failures == 0) {
        std::printf("test_wave31_rings: all %d checks passed\n", g_checks);
        return 0;
    }
    std::fprintf(stderr, "test_wave31_rings: %d of %d checks FAILED\n",
                 g_failures, g_checks);
    return 1;
}
