// Unit tests for the Wave 31B hand-ported missile weapons
// (src/game/.../items/weapon/missiles/{Bolas,FishingSpear,ForceCube,
// HeavyBoomerang,Javelin,Kunai,Shuriken,ThrowingClub,ThrowingHammer,
// ThrowingSpear,Tomahawk,Trident}.{h,cpp}).
//
// WHAT THIS PINS:
//   * every instance initialiser against its Java source: tier,
//     hitSoundPitch, baseUses and sticky (the asset ids image/hitSound are
//     unported and stay at the base defaults);
//   * every hand-ported stat formula: Bolas min/max, Tomahawk min/max,
//     Kunai/Shuriken/HeavyBoomerang/ThrowingClub/ThrowingHammer max, the two
//     club pickup delays, and MissileWeapon's inherited min/max through
//     Javelin;
//   * Tomahawk's bleed formulas, including the no-hero branch of
//     minBleed()/maxBleed() (with no hero the unported ring bonus is 0);
//   * ForceCube::hitSound() being deliberately silent (the base would abort);
//   * Shuriken::castDelay()'s two branches with a real Hero and tracker;
//   * the nested buffs Shuriken$ShurikenInstantTracker and
//     HeavyBoomerang$CircleBack: registry identity, DURATION, icon id, the
//     fade formula, revivePersists, setup/accessors, the exact CircleBack save
//     key order, a Bundle round trip and the optional return_branch key.
//
// NOT PINNED (they abort by design, see each header): the throw/proc paths
// that end in MissileWeapon's loud stubs, the CircleBack return flight
// (MissileSprite), ForceCube's Hero::shoot tail, and the tracker's tintIcon
// (noosa Image).
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/generated_missiles.generated.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

// After the game headers: java_math.h expects java_string.h/java_list.h to be
// in scope already (the game headers pull them in).
#include "compat/java_math.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace missiles = spdn::items::weapon::missiles;
namespace buffs = spdn::actors::buffs;

const char* const kPrefix =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.";
const char* const kTrackerName =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
    "Shuriken$ShurikenInstantTracker";
const char* const kCircleBackName =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
    "HeavyBoomerang$CircleBack";
const char* const kHeavyBoomerangName =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
    "HeavyBoomerang";
const char* const kFlavourBuffName =
    "com.shatteredpixel.shatteredpixeldungeon.actors.buffs.FlavourBuff";
const char* const kBuffName =
    "com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Buff";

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

void checkNear(float got, float want, const std::string& what) {
    ++g_checks;
    const float diff = got > want ? got - want : want - got;
    if (diff > 1e-4f) {
        std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what.c_str(),
                     static_cast<double>(got), static_cast<double>(want));
        ++g_failures;
    }
}

// Reads the protected MissileWeapon state without changing any behaviour
// (overrides nothing), the StoneFixture convention.
template <class T>
class Probe : public T {
public:
    float baseUses_() const { return this->baseUses; }
    bool sticky_() const { return this->sticky; }
};

template <class T>
void checkInitializer(const char* name, int tier, float pitch, float baseUses,
                      bool sticky) {
    Probe<T> p;
    const std::string ctx = std::string(kPrefix) + name;
    checkEq(p.tier, tier, ctx + ": tier");
    checkNear(p.hitSoundPitch, pitch, ctx + ": hitSoundPitch");
    checkNear(p.baseUses_(), baseUses, ctx + ": baseUses");
    check(p.sticky_() == sticky, ctx + ": sticky");
    check(p.stackable, ctx + ": stackable (MissileWeapon)");
}

// ---------------------------------------------------------------------------
// Initialisers, against each Java source's instance initializer block.
// ---------------------------------------------------------------------------
void testInitializers() {
    checkInitializer<missiles::Bolas>("Bolas", 3, 1.0f, 5.0f, true);
    checkInitializer<missiles::FishingSpear>("FishingSpear", 2, 1.1f, 8.0f,
                                            true);
    checkInitializer<missiles::ForceCube>("ForceCube", 5, 1.0f, 5.0f, false);
    checkInitializer<missiles::HeavyBoomerang>("HeavyBoomerang", 4, 1.0f,
                                              5.0f, false);
    checkInitializer<missiles::Javelin>("Javelin", 4, 1.0f, 8.0f, true);
    checkInitializer<missiles::Kunai>("Kunai", 3, 1.1f, 8.0f, true);
    checkInitializer<missiles::Shuriken>("Shuriken", 2, 1.2f, 5.0f, true);
    checkInitializer<missiles::ThrowingClub>("ThrowingClub", 2, 1.1f, 12.0f,
                                            false);
    checkInitializer<missiles::ThrowingHammer>("ThrowingHammer", 5, 0.8f,
                                              12.0f, false);
    checkInitializer<missiles::ThrowingSpear>("ThrowingSpear", 3, 1.0f, 8.0f,
                                             true);
    checkInitializer<missiles::Tomahawk>("Tomahawk", 4, 0.9f, 5.0f, true);
    checkInitializer<missiles::Trident>("Trident", 5, 0.9f, 8.0f, true);
}

// ---------------------------------------------------------------------------
// Stat formulas.
// ---------------------------------------------------------------------------
void testFormulas() {
    {
        missiles::Bolas b;
        checkEq(b.min(0), 4, "Bolas: min(0) = 2*(tier-1)");
        checkEq(b.min(5), 4, "Bolas: min(5) has 0 scaling");
        checkEq(b.max(0), 9, "Bolas: max(0) = 3*tier");
        checkEq(b.max(3), 15, "Bolas: max(3) = 3*tier + (tier-1)*lvl");
        // No hero: MissileWeapon's no-ring branch.
        checkEq(b.min(), 4, "Bolas: min() with no hero");
        checkEq(b.max(), 9, "Bolas: max() with no hero");
    }
    {
        missiles::Tomahawk t;
        checkEq(t.min(0), 6, "Tomahawk: min(0) = round(1.5*tier)");
        checkEq(t.min(2), 8, "Tomahawk: min(2) = 6 + lvl");
        checkEq(t.max(0), 16, "Tomahawk: max(0) = round(4*tier)");
        checkEq(t.max(2), 22, "Tomahawk: max(2) = 16 + (tier-1)*lvl");
    }
    {
        missiles::Kunai k;
        checkEq(k.max(0), 12, "Kunai: max(0) = 4*tier");
        checkEq(k.max(2), 18, "Kunai: max(2) = 4*tier + tier*lvl");
    }
    {
        missiles::Shuriken s;
        checkEq(s.max(0), 8, "Shuriken: max(0) = 4*tier");
        checkEq(s.max(2), 12, "Shuriken: max(2) = 4*tier + tier*lvl");
        // The tier == 1 branch: 2*lvl instead of tier*lvl.
        s.tier = 1;
        checkEq(s.max(2), 8, "Shuriken: max(2) at tier 1 = 4 + 2*lvl");
    }
    {
        missiles::HeavyBoomerang h;
        checkEq(h.max(0), 16, "HeavyBoomerang: max(0) = 4*tier");
        checkEq(h.max(2), 22, "HeavyBoomerang: max(2) = 16 + 3*lvl");
    }
    {
        missiles::ThrowingClub c;
        checkEq(c.max(0), 8, "ThrowingClub: max(0) = 4*tier");
        checkEq(c.max(2), 12, "ThrowingClub: max(2) = 4*tier + tier*lvl");
        checkNear(c.pickupDelay(), 0.0f, "ThrowingClub: instant pickup");
    }
    {
        missiles::ThrowingHammer h;
        checkEq(h.max(0), 20, "ThrowingHammer: max(0) = 4*tier");
        checkEq(h.max(1), 25, "ThrowingHammer: max(1) = 4*tier + tier*lvl");
        checkNear(h.pickupDelay(), 0.0f, "ThrowingHammer: instant pickup");
    }
    {
        // The already-ported nearest missiles keep MissileWeapon's formulas.
        missiles::Javelin j;
        checkEq(j.min(0), 8, "Javelin: min(0) = 2*tier");
        checkEq(j.max(0), 20, "Javelin: max(0) = 5*tier");
        checkNear(j.pickupDelay(), spdn::items::Item::TIME_TO_PICK_UP,
                  "Javelin: default pickup delay");
    }
}

// ---------------------------------------------------------------------------
// Tomahawk bleed ranges (the pure overloads and the no-hero branch).
// ---------------------------------------------------------------------------
void testBleed() {
    missiles::Tomahawk t;
    checkNear(t.minBleed(0), 3.0f, "Tomahawk: minBleed(0) = 3");
    checkNear(t.minBleed(3), 4.5f, "Tomahawk: minBleed(3) = 3 + lvl/2");
    checkNear(t.maxBleed(0), 6.0f, "Tomahawk: maxBleed(0) = 6");
    checkNear(t.maxBleed(2), 8.0f, "Tomahawk: maxBleed(2) = 6 + lvl");

    // With no hero, RingOfSharpshooting.levelDamageBonus is treated as 0
    // (see Tomahawk.h); the bleed then follows the item's own level.
    t.level(4);
    checkNear(t.minBleed(), 5.0f, "Tomahawk: minBleed() at +4, no ring");
    checkNear(t.maxBleed(), 10.0f, "Tomahawk: maxBleed() at +4, no ring");
}

// ---------------------------------------------------------------------------
// ForceCube's intentionally silent hit sound.
// ---------------------------------------------------------------------------
void testForceCubeHitSound() {
    missiles::ForceCube cube;
    // The base KindOfWeapon::hitSound is a loud stub; ForceCube overrides it
    // with an empty body on purpose (it never hits enemies directly). Getting
    // here means the override is the one that ran.
    cube.hitSound(1.0f);
    check(true, "ForceCube: hitSound is silent");
}

// ---------------------------------------------------------------------------
// Shuriken's instant-throw tracker changes castDelay.
// ---------------------------------------------------------------------------
void testShurikenCastDelay() {
    const spd::Ref<spdn::actors::hero::Hero> hero =
        spd::makeRef<spdn::actors::hero::Hero>();
    missiles::Shuriken s;

    checkNear(s.castDelay(hero.get(), 0), 0.0f,
              "Shuriken: no tracker -> instant throw");

    buffs::Buff::affect<missiles::Shuriken::ShurikenInstantTracker>(
        hero, kTrackerName, 19.0f);
    checkNear(s.castDelay(hero.get(), 0), spdn::items::Item::TIME_TO_THROW,
              "Shuriken: tracker -> normal throw delay");
}

// ---------------------------------------------------------------------------
// The nested buffs.
// ---------------------------------------------------------------------------
void testShurikenTracker() {
    using Tracker = missiles::Shuriken::ShurikenInstantTracker;

    checkEq(Tracker::DURATION, 20, "Tracker: DURATION = 20");

    check(spd::findClass(kTrackerName) != nullptr,
          "Tracker: registry resolves the binary name");
    spd::Bundlable* const raw = spd::newInstance(kTrackerName);
    check(raw != nullptr, "Tracker: newInstance");
    if (raw == nullptr) return;
    const spd::Ref<Tracker> tracker(static_cast<Tracker*>(raw));

    check(tracker->isInstanceOf(kTrackerName), "Tracker: isInstanceOf self");
    check(tracker->isInstanceOf(kFlavourBuffName),
          "Tracker: isInstanceOf FlavourBuff");
    check(tracker->isInstanceOf(kBuffName), "Tracker: isInstanceOf Buff");
    check(tracker->messageClass() != nullptr &&
              std::string(tracker->messageClass()->name) == kTrackerName,
          "Tracker: messageClass name");

    // BuffIndicator.THROWN_WEP = 85 (see Shuriken.cpp).
    checkEq(tracker->icon(), 85, "Tracker: icon = THROWN_WEP");

    const float expected = spd::Math::max(
        0.0f, (static_cast<float>(Tracker::DURATION) -
               tracker->visualcooldown()) /
                  static_cast<float>(Tracker::DURATION));
    checkNear(tracker->iconFadePercent(), expected,
              "Tracker: iconFadePercent = max(0, (20 - cd) / 20)");
}

void testCircleBack() {
    using CircleBack = missiles::HeavyBoomerang::CircleBack;

    check(spd::findClass(kCircleBackName) != nullptr,
          "CircleBack: registry resolves the binary name");

    const spd::Ref<missiles::HeavyBoomerang> boom =
        spd::makeRef<missiles::HeavyBoomerang>();
    const spd::Ref<CircleBack> cb = spd::makeRef<CircleBack>();
    check(cb->revivePersists, "CircleBack: revivePersists = true");

    cb->setup(boom, 5, 11, 3, 1);
    checkEq(cb->returnPos(), 11, "CircleBack: returnPos()");
    checkEq(cb->activeDepth(), 3, "CircleBack: activeDepth()");

    spd::Bundle saved;
    cb->storeInBundle(saved);
    const std::vector<std::string> wantKeys = {
        "time",     "id",           "boomerang",   "thrown_pos",
        "return_pos", "return_depth", "return_branch"};
    check(saved.getKeys() == wantKeys,
          "CircleBack: save key order is Actor+Buff+CircleBack's");

    saved.putString("__className", kCircleBackName);
    spd::Bundle parent;
    parent.putBundle("buff", saved);
    spd::Bundlable* const raw = parent.get("buff");
    check(raw != nullptr, "CircleBack: Bundle.get restores through the registry");
    if (raw != nullptr) {
        const spd::Ref<CircleBack> restored(static_cast<CircleBack*>(raw));
        check(restored->isInstanceOf(kCircleBackName),
              "CircleBack: restored identity");
        checkEq(restored->returnPos(), 11, "CircleBack: restored returnPos");
        checkEq(restored->activeDepth(), 3,
                "CircleBack: restored returnDepth");
    }

    // return_branch is optional on restore (pre-branch saves): absent -> 0.
    spd::Bundle noBranch;
    cb->storeInBundle(noBranch);
    check(noBranch.remove("return_branch"),
          "CircleBack: return_branch was stored");
    noBranch.putString("__className", kCircleBackName);
    spd::Bundle parent2;
    parent2.putBundle("buff", noBranch);
    spd::Bundlable* const raw2 = parent2.get("buff");
    check(raw2 != nullptr, "CircleBack: restores without return_branch");
    if (raw2 != nullptr) {
        const spd::Ref<CircleBack> restored2(static_cast<CircleBack*>(raw2));
        checkEq(restored2->returnPos(), 11,
                "CircleBack: returnPos without return_branch");
        checkEq(restored2->activeDepth(), 3,
                "CircleBack: returnDepth without return_branch");
    }

    // The saved boomerang restores as a HeavyBoomerang (its own registration).
    spd::Bundle boomBundle;
    boom->storeInBundle(boomBundle);
    boomBundle.putString("__className", kHeavyBoomerangName);
    spd::Bundle outer;
    outer.putBundle("boomerang", boomBundle);
    spd::Bundlable* const boomRaw = outer.get("boomerang");
    check(boomRaw != nullptr, "HeavyBoomerang: restores through the registry");
    if (boomRaw != nullptr) {
        check(std::string(boomRaw->javaClassName()) == kHeavyBoomerangName,
              "HeavyBoomerang: restored class");
    }
}

}  // namespace

int main() {
    testInitializers();
    testFormulas();
    testBleed();
    testForceCubeHitSound();
    testShurikenCastDelay();
    testShurikenTracker();
    testCircleBack();

    if (g_failures == 0) {
        std::printf("test_wave31_missiles: all %d checks passed\n", g_checks);
        return 0;
    }
    std::fprintf(stderr, "test_wave31_missiles: %d of %d checks FAILED\n",
                 g_failures, g_checks);
    return 1;
}
