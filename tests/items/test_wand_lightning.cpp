// Unit tests for the hand-ported WandOfLightning
// (src/game/.../items/wands/WandOfLightning.{h,cpp}).
//
// WHAT THIS PINS:
//   1. the DamageWand stat formulas min(int) = 5+lvl, max(int) = 10+5*lvl and
//      their no-arg overloads over buffedLvl();
//   2. the class identity, the MessageClass chain and the registry entry;
//   3. the Wand save format (no new state) and its Bundle round trip;
//   4. arc(): the recursive chain over adjacent enemies, water widening the
//      arc from 1 to 2 cells, an active LightningCharge widening it further,
//      and the hero-only-adjacent rule (with Dungeon.hero installed through
//      Dungeon::setHeroCharProvider);
//   5. the per-target damage multiplier: 0.4 + 0.6/affected, or 1 in water;
//   6. onHit(): the proc eventually applies LightningCharge (POSITIVE);
//   7. the nested LightningCharge: DURATION, icon 55 (Java's IMBUE), the
//      hardlight tint, the -fno-rtti identity and its Bundle round trip.
//
// onZap() itself is not driven here: its per-target wandProc() call is a loud
// stub in Wand.cpp (hero subclasses, TalismanOfForesight, SoulMark,
// GuidingLight), which this wand does not own.
//
// All actors stand on interior cells of an 8x8 open map. No gtest, no
// exceptions, no RTTI: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "compat/java_string.h"
#include "compat/java_list.h"
#include "compat/java_math.h"

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/DamageWand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/Wand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfLightning.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace wands = spdn::items::wands;
namespace actors = spdn::actors;
namespace levels = spdn::levels;
namespace mechanics = spdn::mechanics;
namespace buffs = actors::buffs;
namespace items = spdn::items;

const char* const kName =
    "com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfLightning";
const char* const kCharge =
    "com.shatteredpixel.shatteredpixeldungeon.items.wands."
    "WandOfLightning$LightningCharge";
const char* const kDamageWand =
    "com.shatteredpixel.shatteredpixeldungeon.items.wands.DamageWand";
const char* const kWand =
    "com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand";
const char* const kItem =
    "com.shatteredpixel.shatteredpixeldungeon.items.Item";
const char* const kFlavourBuff =
    "com.shatteredpixel.shatteredpixeldungeon.actors.buffs.FlavourBuff";

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const char* what) {
    ++g_checks;
    if (!ok) {
        std::fprintf(stderr, "FAIL: %s\n", what);
        ++g_failures;
    }
}

void checkEq(long long got, long long want, const char* what) {
    ++g_checks;
    if (got != want) {
        std::fprintf(stderr, "FAIL: %s (got %lld, want %lld)\n", what, got,
                     want);
        ++g_failures;
    }
}

void checkNear(float got, float want, const char* what) {
    ++g_checks;
    const float diff = got > want ? got - want : want - got;
    if (diff > 1e-4f) {
        std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what, got, want);
        ++g_failures;
    }
}

// ---------------------------------------------------------------------------
// Fixtures
// ---------------------------------------------------------------------------

// The smallest concrete Level: a w x h open floor. Same shape as the other
// suites' fixtures (duplicated because check_includes forbids `../` includes).
class LightningTestLevel : public levels::Level {
public:
    const char* javaClassName() const override {
        return "com.spdtest.items.LightningTestLevel";
    }

    void open(int w, int h) {
        setSize(w, h);
        for (int32_t& tile : map) {
            tile = levels::Terrain::EMPTY;
        }
        buildFlagMaps();
    }

protected:
    bool build() override { return true; }
    void createMobs() override {}
    void createItems() override {}
};

// A plain Char that only exists so Actor.findChar() can report its cell.
class TestChar : public actors::Char {
public:
    const char* javaClassName() const override {
        return "com.spdtest.items.LightningTestChar";
    }
    bool act() override { return false; }
};

// Exposes the protected port surface the way a Java test subclass would.
class LightningProbe : public wands::WandOfLightning {
public:
    using wands::WandOfLightning::affected;
    using wands::WandOfLightning::arc;
    using wands::WandOfLightning::damageMultiplier;

    static void setCurUser(actors::hero::Hero* hero) { curUser = hero; }
    static void clearCurUser() { curUser = nullptr; }
};

spd::Ref<LightningTestLevel> g_level;
spd::Ref<actors::hero::Hero> g_hero;
actors::Char* g_heroStandIn = nullptr;

actors::Char* heroProvider() {
    return g_heroStandIn;
}

void resetWorld() {
    actors::Actor::clear();
    spdn::Dungeon::level = nullptr;
    spdn::Dungeon::hero = nullptr;
    spdn::Dungeon::setHeroCharProvider(nullptr);
    LightningProbe::clearCurUser();
    g_heroStandIn = nullptr;
    g_level = nullptr;
    g_hero = nullptr;
    spd::game::com::watabou::utils::Random::resetGenerators();
}

// Installs an open 8x8 level, a curUser hero and a fresh Random stream.
void openLevel() {
    resetWorld();
    g_level = spd::makeRef<LightningTestLevel>();
    g_level->open(8, 8);
    spdn::Dungeon::level = g_level;
    g_hero = spd::makeRef<actors::hero::Hero>();
    LightningProbe::setCurUser(g_hero.get());
}

int cell(int x, int y) {
    return x + y * 8;
}

spd::Ref<TestChar> addCharAt(int pos) {
    const spd::Ref<TestChar> ch = spd::makeRef<TestChar>();
    ch->pos = pos;
    actors::Actor::add(ch);
    return ch;
}

// A bolt aimed at `at` from its left neighbour, stopping at the target:
// collisionPos is exactly `at`. Note that Ballistica(at, at, ...) is NOT a
// self-bolt: with a zero delta Bresenham keeps stepping (-width, then -1)
// until it leaves the map, exactly as in Java, so its collisionPos is some
// unrelated cell near the map edge.
mechanics::Ballistica boltAt(int at) {
    return mechanics::Ballistica(at - 1, at,
                                 mechanics::Ballistica::STOP_TARGET);
}

// ---------------------------------------------------------------------------
// Construction, stats, identity
// ---------------------------------------------------------------------------
void testConstruction() {
    wands::WandOfLightning w;

    checkEq(w.maxCharges, 2, "Wand's base maxCharges (no override)");
    checkEq(w.curCharges, 2, "curCharges = maxCharges");
    checkEq(w.chargesPerCast(), 1, "chargesPerCast() inherited 1");
    checkEq(w.initialCharges(), 2, "initialCharges() inherited 2");
    checkEq(w.image_, spd::game::com::shatteredpixel::shatteredpixeldungeon::sprites::ItemSpriteSheet::WAND_LIGHTNING, "image is WAND_LIGHTNING");
    check(w.defaultAction().equals(wands::Wand::AC_ZAP),
          "default action is ZAP");
    check(w.usesTargeting, "uses targeting");
    check(w.bones, "bones");
}

void testStats() {
    wands::WandOfLightning w;

    checkEq(w.min(0), 5, "min(0) = 5");
    checkEq(w.min(3), 8, "min(3) = 8");
    checkEq(w.max(0), 10, "max(0) = 10");
    checkEq(w.max(1), 15, "max(1) = 15");
    checkEq(w.max(5), 35, "max(5) = 35");

    checkEq(w.min(), 5, "min() at +0");
    checkEq(w.max(), 10, "max() at +0");
    w.level(2);
    checkEq(w.min(), 7, "min() at +2");
    checkEq(w.max(), 20, "max() at +2");
}

void testIdentity() {
    wands::WandOfLightning w;
    check(std::strcmp(w.javaClassName(), kName) == 0, "javaClassName");
    check(w.isInstanceOf(kName), "isInstanceOf(WandOfLightning)");
    check(w.isInstanceOf(kDamageWand), "isInstanceOf(DamageWand)");
    check(w.isInstanceOf(kWand), "isInstanceOf(Wand)");
    check(w.isInstanceOf(kItem), "isInstanceOf(Item)");
    check(!w.isInstanceOf(
              "com.shatteredpixel.shatteredpixeldungeon.items.wands."
              "WandOfFrost"),
          "not a WandOfFrost");
    check(w.messageClass() != nullptr &&
              std::strcmp(w.messageClass()->name, kName) == 0,
          "messageClass name");
    check(w.messageClass()->superclass != nullptr &&
              std::strcmp(w.messageClass()->superclass->name, kDamageWand) == 0,
          "messageClass links to DamageWand");

    spd::Bundlable* const raw = spd::newInstance(kName);
    check(raw != nullptr, "registry constructs the wand");
    if (raw != nullptr) {
        const spd::Ref<wands::WandOfLightning> made(
            static_cast<wands::WandOfLightning*>(raw));
        checkEq(made->maxCharges, 2, "registry-built maxCharges");
    }
}

// ---------------------------------------------------------------------------
// Save format
// ---------------------------------------------------------------------------
void testBundle() {
    wands::WandOfLightning w;
    w.level(2);
    w.levelKnown = true;
    w.curCharges = 3;
    w.curChargeKnown = true;
    w.partialCharge = 0.25f;

    spd::Bundle saved;
    w.storeInBundle(saved);
    const std::vector<std::string> wantKeys = {
        "quantity",       "level",          "levelKnown",
        "cursed",         "cursedKnown",    "kept_lost",
        "uses_left_to_id", "available_uses", "curCharges",
        "curChargeKnown", "partialCharge",  "curse_infusion_bonus",
        "resin_bonus"};
    check(saved.getKeys() == wantKeys,
          "save key order is Item+Wand's (no new state)");

    saved.putString("__className", kName);
    spd::Bundle parent;
    parent.putBundle("it", saved);
    spd::Bundlable* const raw = parent.get("it");
    check(raw != nullptr, "Bundle.get restores through the registry");
    if (raw != nullptr) {
        const spd::Ref<wands::WandOfLightning> restored(
            static_cast<wands::WandOfLightning*>(raw));
        checkEq(restored->level(), 2, "restored level");
        checkEq(restored->maxCharges, 4, "restore recomputes maxCharges");
        checkEq(restored->curCharges, 3, "restored curCharges");
        check(restored->curChargeKnown, "restored curChargeKnown");
        checkNear(restored->partialCharge, 0.25f, "restored partialCharge");
        check(restored->levelKnown, "restored levelKnown");
    }
}

// ---------------------------------------------------------------------------
// arc(): the recursive chain
// ---------------------------------------------------------------------------
void testArcChainsAdjacentEnemies() {
    openLevel();
    const spd::Ref<TestChar> src = addCharAt(cell(2, 3));
    const spd::Ref<TestChar> a = addCharAt(cell(3, 3));
    const spd::Ref<TestChar> b = addCharAt(cell(4, 3));
    // A char well away from every affected cell is out of the chain.
    const spd::Ref<TestChar> distant = addCharAt(cell(6, 6));

    LightningProbe probe;
    probe.fx(boltAt(src->pos));

    checkEq(probe.affected.size(), 3, "chain hits src, a and b");
    check(probe.affected.contains(src.get()), "src is in affected");
    check(probe.affected.contains(a.get()), "a is in affected");
    check(probe.affected.contains(b.get()), "b is in affected");
    check(!probe.affected.contains(distant.get()), "distant is out of reach");

    // A second fx() starts from a clean list.
    probe.fx(boltAt(src->pos));
    checkEq(probe.affected.size(), 3, "fx clears affected first");

    resetWorld();
}

void testArcWaterWidensReach() {
    openLevel();
    const spd::Ref<TestChar> src = addCharAt(cell(2, 3));
    const spd::Ref<TestChar> twoAway = addCharAt(cell(4, 3));

    LightningProbe probe;
    probe.fx(boltAt(src->pos));
    checkEq(probe.affected.size(), 1, "dry floor: 2 cells is out of reach");

    g_level->water[static_cast<size_t>(src->pos)] = 1;
    probe.fx(boltAt(src->pos));
    checkEq(probe.affected.size(), 2, "water: the arc reaches 2 cells");
    check(probe.affected.contains(twoAway.get()),
          "the 2-away char is chained through water");

    resetWorld();
}

void testArcLightningChargeWidensReach() {
    openLevel();
    const spd::Ref<TestChar> src = addCharAt(cell(2, 3));
    const spd::Ref<TestChar> twoAway = addCharAt(cell(4, 3));

    const spd::Ref<wands::WandOfLightning::LightningCharge> charge =
        spd::makeRef<wands::WandOfLightning::LightningCharge>();
    check(charge->attachTo(*g_hero), "LightningCharge attaches to the hero");

    LightningProbe probe;
    probe.fx(boltAt(src->pos));
    checkEq(probe.affected.size(), 2,
            "LightningCharge on curUser widens the arc");
    check(probe.affected.contains(twoAway.get()),
          "the 2-away char is chained while charged");

    resetWorld();
}

void testArcHeroOnlyAdjacent() {
    openLevel();
    const spd::Ref<TestChar> src = addCharAt(cell(2, 3));
    g_level->water[static_cast<size_t>(src->pos)] = 1;

    g_hero->pos = cell(4, 3);  // two cells away
    actors::Actor::add(g_hero);
    g_heroStandIn = g_hero.get();
    spdn::Dungeon::hero = g_hero;
    spdn::Dungeon::setHeroCharProvider(&heroProvider);

    LightningProbe probe;
    probe.fx(boltAt(src->pos));
    checkEq(probe.affected.size(), 1,
            "the hero is skipped at distance 2");

    g_hero->pos = cell(3, 3);  // adjacent
    probe.fx(boltAt(src->pos));
    checkEq(probe.affected.size(), 2, "the adjacent hero is zapped");
    check(probe.affected.contains(g_hero.get()), "hero is in affected");

    resetWorld();
}

// ---------------------------------------------------------------------------
// The per-target multiplier
// ---------------------------------------------------------------------------
void testDamageMultiplier() {
    openLevel();
    const spd::Ref<TestChar> src = addCharAt(cell(2, 3));
    addCharAt(cell(3, 3));
    addCharAt(cell(4, 3));

    LightningProbe probe;
    probe.fx(boltAt(src->pos));
    checkEq(probe.affected.size(), 3, "three targets");
    checkNear(probe.damageMultiplier(src->pos), 0.4f + 0.6f / 3.0f,
              "3 targets: 0.4 + 0.6/3");

    g_level->water[static_cast<size_t>(src->pos)] = 1;
    checkNear(probe.damageMultiplier(src->pos), 1.0f,
              "water collision: full damage");

    resetWorld();

    // One target: the formula is 1.0 either way.
    openLevel();
    const spd::Ref<TestChar> solo = addCharAt(cell(2, 3));
    LightningProbe one;
    one.fx(boltAt(solo->pos));
    checkEq(one.affected.size(), 1, "one target");
    checkNear(one.damageMultiplier(solo->pos), 1.0f, "1 target: 0.4+0.6");

    resetWorld();
}

// ---------------------------------------------------------------------------
// onHit()
// ---------------------------------------------------------------------------
void testOnHitAppliesCharge() {
    openLevel();
    const spd::Ref<TestChar> attacker = spd::makeRef<TestChar>();

    wands::WandOfLightning wand;
    // lvl 0 proc chance is 25%; 200 draws cannot miss with any real stream.
    for (int i = 0; i < 200 && attacker->buff(kCharge) == nullptr; ++i) {
        wand.onHit(attacker.get(), nullptr, 0);
    }
    const spd::Ref<buffs::Buff> charge = attacker->buff(kCharge);
    check(charge != nullptr, "onHit eventually applies LightningCharge");
    if (charge != nullptr) {
        check(charge->isInstanceOf(kCharge), "the applied buff is the charge");
    }

    resetWorld();
}

// ---------------------------------------------------------------------------
// LightningCharge
// ---------------------------------------------------------------------------
void testLightningCharge() {
    wands::WandOfLightning::LightningCharge lc;

    check(lc.type == buffs::Buff::buffType::POSITIVE,
          "LightningCharge is POSITIVE");
    checkNear(lc.DURATION, 10.0f, "DURATION = 10f");
    checkEq(lc.icon(), 55, "icon is BuffIndicator.IMBUE (55)");

    spd::game::com::watabou::noosa::Image icon;
    lc.tintIcon(icon);
    checkNear(icon.rm, 1.0f, "tint red");
    checkNear(icon.gm, 1.0f, "tint green");
    checkNear(icon.bm, 0.0f, "tint blue");

    check(lc.isInstanceOf(kCharge), "isInstanceOf(LightningCharge)");
    check(lc.isInstanceOf(kFlavourBuff), "isInstanceOf(FlavourBuff)");
    check(!lc.isInstanceOf(kName), "not the wand itself");
    check(lc.messageClass() != nullptr &&
              std::strcmp(lc.messageClass()->name, kCharge) == 0,
          "LightningCharge messageClass name");
}

void testLightningChargeBundle() {
    wands::WandOfLightning::LightningCharge lc;

    spd::Bundle saved;
    lc.storeInBundle(saved);
    // Actor writes time/id; Buff writes mnemonicExtended only when true;
    // LightningCharge adds no state of its own.
    const std::vector<std::string> wantKeys = {"time", "id"};
    check(saved.getKeys() == wantKeys,
          "LightningCharge saves only Actor's time/id");

    saved.putString("__className", kCharge);
    spd::Bundle parent;
    parent.putBundle("it", saved);
    spd::Bundlable* const raw = parent.get("it");
    check(raw != nullptr, "LightningCharge restores through the registry");
    if (raw != nullptr) {
        const spd::Ref<wands::WandOfLightning::LightningCharge> restored(
            static_cast<wands::WandOfLightning::LightningCharge*>(raw));
        check(restored->type == buffs::Buff::buffType::POSITIVE,
              "restored type is POSITIVE");
        check(restored->isInstanceOf(kCharge), "restored identity");
    }
}

}  // namespace

int main() {
    testConstruction();
    testStats();
    testIdentity();
    testBundle();
    testArcChainsAdjacentEnemies();
    testArcWaterWidensReach();
    testArcLightningChargeWidensReach();
    testArcHeroOnlyAdjacent();
    testDamageMultiplier();
    testOnHitAppliesCharge();
    testLightningCharge();
    testLightningChargeBundle();

    if (g_failures == 0) {
        std::printf("test_wand_lightning: all %d checks passed\n", g_checks);
        return 0;
    }
    std::fprintf(stderr, "test_wand_lightning: %d of %d checks FAILED\n",
                 g_failures, g_checks);
    return 1;
}
