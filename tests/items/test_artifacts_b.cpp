// Unit tests for the Wave 29B core artifacts HornOfPlenty,
// MasterThievesArmband and LloydsBeacon plus their nested buffs
// (src/game/.../items/artifacts/{HornOfPlenty,MasterThievesArmband,
// LloydsBeacon}.{h,cpp}).
//
// WHAT THIS PINS:
//  1. Identity: the JVM binary names, registry construction where no
//     generated stub shares the name (the nested non-static buffs), the
//     isInstanceOf chains artifact -> Artifact -> KindofMisc -> EquipableItem
//     -> Item and buff -> ArtifactBuff -> Buff (StolenTracker ->
//     CounterBuff -> Buff), and the Messages chains with real text.
//  2. The Java instance initializers: HornOfPlenty (chargeCap 5, SNACK),
//     MasterThievesArmband (chargeCap 5, STEAL) and LloydsBeacon (levelCap 3,
//     chargeCap 3, ZAP, usesTargeting); the level/upgrade charge-cap math.
//  3. HornOfPlenty: charge rollover, the hornRecharge gain curve, the
//     food-energy upgrade math (plain food and the PhantomMeat bonus),
//     execute(SNACK/EAT)'s hunger-derived charge spend, actions() and desc().
//  4. MasterThievesArmband: charge rollover, upgrade cap, Thievery gain
//     (including the strict `>` boundary), steal()/stealChance()/
//     chargesToUse(), StolenTracker, and the onSelectTarget guards plus a
//     stealFromMob pass with a probe mob.
//  5. LloydsBeacon: SET records depth+pos, same-depth RETURN appears and
//     displaces a mob, the ZAP path spends charge and relocates through
//     teleportTargetTo(), and beaconRecharge's curve plus its LockedFloor gate.
//  6. The Bundle round trips for all three artifacts and their nested buffs,
//     with Java's exact key order.
//
// The outer artifacts still have generated unportedClass() stubs in
// src/compat/bundle_class_registry.generated.cpp (regenerated on integration),
// so those save round trips are done directly through store/restore; the
// nested non-static buffs have no stub and are also restored through the
// registry.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <optional>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_string.h"
#include "compat/java_list.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Hunger.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/LockedFloor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/HornOfPlenty.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/LloydsBeacon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/MasterThievesArmband.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/Food.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/generated_food.generated.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = spdn::actors;
namespace hero_ns = actors::hero;
namespace buffs_ns = actors::buffs;
namespace mobs_ns = actors::mobs;
namespace items_ns = spdn::items;
namespace food_ns = items_ns::food;
namespace artifacts = items_ns::artifacts;
namespace levels = spdn::levels;
namespace messages = spdn::messages;

const char* const kHorn =
    "com.shatteredpixel.shatteredpixeldungeon.items.artifacts.HornOfPlenty";
const char* const kHornRecharge =
    "com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
    "HornOfPlenty$hornRecharge";
const char* const kArmband =
    "com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
    "MasterThievesArmband";
const char* const kThievery =
    "com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
    "MasterThievesArmband$Thievery";
const char* const kStolenTracker =
    "com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
    "MasterThievesArmband$StolenTracker";
const char* const kBeacon =
    "com.shatteredpixel.shatteredpixeldungeon.items.artifacts.LloydsBeacon";
const char* const kBeaconRecharge =
    "com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
    "LloydsBeacon$beaconRecharge";
const char* const kArtifact =
    "com.shatteredpixel.shatteredpixeldungeon.items.artifacts.Artifact";
const char* const kArtifactBuff =
    "com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
    "Artifact$ArtifactBuff";
const char* const kKindofMisc =
    "com.shatteredpixel.shatteredpixeldungeon.items.KindofMisc";
const char* const kEquipable =
    "com.shatteredpixel.shatteredpixeldungeon.items.EquipableItem";
const char* const kItem =
    "com.shatteredpixel.shatteredpixeldungeon.items.Item";
const char* const kBuff =
    "com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Buff";
const char* const kCounterBuff =
    "com.shatteredpixel.shatteredpixeldungeon.actors.buffs.CounterBuff";
const char* const kMagicImmune =
    "com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MagicImmune";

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
    if (diff > 1e-5f) {
        std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what,
                     static_cast<double>(got), static_cast<double>(want));
        ++g_failures;
    }
}

void checkStr(const spd::String& got, const char* want, const char* what) {
    ++g_checks;
    if (!got.equals(want)) {
        std::fprintf(stderr, "FAIL: %s\n  got  \"%s\"\n  want \"%s\"\n", what,
                     got.c_str(), want);
        ++g_failures;
    }
}

void checkContains(const spd::String& got, const char* part, const char* what) {
    ++g_checks;
    if (!got.contains(part)) {
        std::fprintf(stderr, "FAIL: %s (\"%s\" not in \"%s\")\n", what, part,
                     got.c_str());
        ++g_failures;
    }
}

// The smallest concrete Level (Level is abstract in Java too).
class TestLevel : public levels::Level {
public:
    const char* javaClassName() const override {
        return "com.testartifactsb.TestLevel";
    }

protected:
    bool build() override { return true; }
    void createMobs() override {}
    void createItems() override {}
};

// A mob with the two methods the armband callback needs under control: the
// loot roll is forced to 0 so the callback stops before createLoot().
class ProbeMob : public mobs_ns::Mob {
public:
    const char* javaClassName() const override {
        return "com.testartifactsb.ProbeMob";
    }
    float lootChance() override { return 0.0f; }
};

actors::Char* heroProvider() {
    return spdn::Dungeon::hero.get();
}

int g_observed = 0;
void countObserve() { ++g_observed; }

// A square EMPTY level plus, unless disabled, an installed Hero. Border cells
// stay solid, so tests use interior cells only.
struct Fixture {
    spd::Ref<TestLevel> level;
    spd::Ref<hero_ns::Hero> hero;
    int size_ = 9;

    explicit Fixture(int size = 9, bool installHero = true) : size_(size) {
        spdn::Dungeon::setHeroCharProvider(nullptr);
        spdn::Dungeon::hero = nullptr;
        actors::Actor::clear();
        spdn::Dungeon::setObserveHookForTest(nullptr);
        g_observed = 0;

        level = spd::makeRef<TestLevel>();
        level->setSize(size, size);
        level->map.assign(static_cast<size_t>(size * size), levels::Terrain::EMPTY);
        level->buildFlagMaps();
        level->heroFOV.assign(static_cast<size_t>(size * size), 0);
        level->visited.assign(static_cast<size_t>(size * size), 0);
        spdn::Dungeon::level = level;
        spdn::Dungeon::depth = 1;
        spdn::Dungeon::gold = 0;

        hero = spd::makeRef<hero_ns::Hero>();
        if (installHero) {
            spdn::Dungeon::hero = hero;
            spdn::Dungeon::setHeroCharProvider(&heroProvider);
        }
    }

    ~Fixture() {
        actors::Actor::clear();
        spdn::Dungeon::setHeroCharProvider(nullptr);
        spdn::Dungeon::hero = nullptr;
        spdn::Dungeon::level = nullptr;
        spdn::Dungeon::depth = 1;
        spdn::Dungeon::gold = 0;
        spdn::Dungeon::setObserveHookForTest(nullptr);
    }

    Fixture(const Fixture&) = delete;
    Fixture& operator=(const Fixture&) = delete;

    int cell(int x, int y) const { return y * size_ + x; }
};

// A stand-in for the unported MagicImmune: buff() is an exact dotted-name
// match, so this is the one buff a ported body can see as MagicImmune.
class FakeMagicImmune : public buffs_ns::Buff {
public:
    const char* javaClassName() const override { return kMagicImmune; }
};

// A plain item with a controllable price, for the armband's charge math.
class ProbeItem : public items_ns::Item {
public:
    explicit ProbeItem(int worth = 10) : worth_(worth) {}
    const char* javaClassName() const override {
        return "com.testartifactsb.ProbeItem";
    }
    int value() override { return worth_; }

private:
    int worth_;
};

// ---------------------------------------------------------------------------
// Accessor subclasses: only the protected Artifact state, for assertions.
// ---------------------------------------------------------------------------

class TestHorn : public artifacts::HornOfPlenty {
public:
    int chargeNow() const { return charge_; }
    void setCharge(int v) { charge_ = v; }
    int chargeCapNow() const { return chargeCap; }
    void setChargeCap(int v) { chargeCap = v; }
    float partialNow() const { return partialCharge; }
    void setPartial(float v) { partialCharge = v; }
    int expNow() const { return exp; }
    void setExp(int v) { exp = v; }
    int levelCapNow() const { return levelCap; }
    int cooldownNow() const { return cooldown; }
    spd::Ref<artifacts::Artifact::ArtifactBuff> passiveNow() const {
        return passiveBuff_;
    }
};

class TestArmband : public artifacts::MasterThievesArmband {
public:
    int chargeNow() const { return charge_; }
    void setCharge(int v) { charge_ = v; }
    int chargeCapNow() const { return chargeCap; }
    void setChargeCap(int v) { chargeCap = v; }
    float partialNow() const { return partialCharge; }
    void setPartial(float v) { partialCharge = v; }
    int expNow() const { return exp; }
    void setExp(int v) { exp = v; }
    int levelCapNow() const { return levelCap; }
    int cooldownNow() const { return cooldown; }
    spd::Ref<artifacts::Artifact::ArtifactBuff> passiveNow() const {
        return passiveBuff_;
    }
};

class TestBeacon : public artifacts::LloydsBeacon {
public:
    int chargeNow() const { return charge_; }
    void setCharge(int v) { charge_ = v; }
    int chargeCapNow() const { return chargeCap; }
    void setChargeCap(int v) { chargeCap = v; }
    float partialNow() const { return partialCharge; }
    void setPartial(float v) { partialCharge = v; }
    int expNow() const { return exp; }
    int levelCapNow() const { return levelCap; }
    int cooldownNow() const { return cooldown; }
    spd::Ref<artifacts::Artifact::ArtifactBuff> passiveNow() const {
        return passiveBuff_;
    }
};

// storedFoodEnergy is private in HornOfPlenty; the Bundle pair is its public
// seam, so these read and write it the same way a save does.
int storedFoodEnergyNow(const artifacts::HornOfPlenty& horn) {
    spd::Bundle bundle;
    horn.storeInBundle(bundle);
    return bundle.getInt("stored");
}

void setStoredFoodEnergy(artifacts::HornOfPlenty& horn, int value) {
    spd::Bundle bundle;
    horn.storeInBundle(bundle);
    bundle.putInt("stored", value);
    // Item.restoreFromBundle applies the saved level as an upgrade on top of
    // the current one (it assumes a freshly constructed object), so reset the
    // level first or the horn would gain a level on every write.
    horn.level(0);
    horn.restoreFromBundle(bundle);
}

// ---------------------------------------------------------------------------
// HornOfPlenty
// ---------------------------------------------------------------------------

void testHornIdentity() {
    artifacts::HornOfPlenty horn;
    checkStr(spd::String(horn.javaClassName()), kHorn, "horn javaClassName");
    check(horn.isInstanceOf(kHorn), "horn is itself");
    check(horn.isInstanceOf(kArtifact), "horn is Artifact");
    check(horn.isInstanceOf(kKindofMisc), "horn is KindofMisc");
    check(horn.isInstanceOf(kEquipable), "horn is EquipableItem");
    check(horn.isInstanceOf(kItem), "horn is Item");
    check(!horn.isInstanceOf(kBuff), "horn is not a Buff");

    const messages::MessageClass* c = horn.messageClass();
    check(c != nullptr, "horn messageClass non-null");
    if (c != nullptr) {
        checkEq(std::string(c->name) == std::string(kHorn) ? 1 : 0, 1,
                "chain: HornOfPlenty");
        c = c->superclass;
    }
    if (c != nullptr) {
        checkEq(std::string(c->name) == std::string(kArtifact) ? 1 : 0, 1,
                "chain: Artifact");
    }

    checkStr(messages::Messages::get(horn.messageClass(), "name"),
             "horn of plenty", "Messages: horn name");
    checkStr(messages::Messages::get(horn.messageClass(), "ac_snack"),
             "SNACK", "Messages: ac_snack");
    checkStr(messages::Messages::get(horn.messageClass(), "ac_eat"), "EAT",
             "Messages: ac_eat");
    checkStr(messages::Messages::get(horn.messageClass(), "ac_store"),
             "STORE", "Messages: ac_store");

    // The nested buff's identity chain.
    const spd::Ref<artifacts::HornOfPlenty::hornRecharge> buff =
        spd::makeRef<artifacts::HornOfPlenty::hornRecharge>();
    checkStr(spd::String(buff->javaClassName()), kHornRecharge,
             "hornRecharge javaClassName");
    check(buff->isInstanceOf(kHornRecharge), "hornRecharge is itself");
    check(buff->isInstanceOf(kArtifactBuff), "hornRecharge is ArtifactBuff");
    check(buff->isInstanceOf(kBuff), "hornRecharge is Buff");

    // The nested non-static buff has no generated stub, so the registry
    // really constructs our class.
    spd::Bundlable* const raw = spd::newInstance(kHornRecharge);
    check(raw != nullptr, "registry constructs hornRecharge");
    if (raw != nullptr) {
        const spd::Ref<artifacts::HornOfPlenty::hornRecharge> made(
            static_cast<artifacts::HornOfPlenty::hornRecharge*>(raw));
        check(made->horn_ == nullptr, "registry-built buff has no owner");
    }
}

void testHornConstructorAndLevel() {
    const spd::Ref<TestHorn> horn = spd::makeRef<TestHorn>();
    checkEq(horn->level(), 0, "horn starts at level 0");
    checkEq(horn->chargeNow(), 0, "horn charge 0");
    checkEq(horn->chargeCapNow(), 5, "horn chargeCap = 5 + level/2");
    checkNear(horn->partialNow(), 0.0f, "horn partial 0");
    checkEq(horn->expNow(), 0, "horn exp 0");
    checkEq(horn->levelCapNow(), 10, "horn levelCap 10");
    checkStr(horn->defaultAction(), "SNACK", "horn default action SNACK");
    check(!horn->unique, "horn is not unique");

    horn->level(4);
    checkEq(horn->level(), 4, "horn level(4)");
    checkEq(horn->chargeCapNow(), 7, "level(4) -> chargeCap 7");

    horn->upgrade();
    checkEq(horn->level(), 5, "horn upgrade");
    checkEq(horn->chargeCapNow(), 7, "level 5 -> chargeCap 7 (integer /2)");

    horn->upgrade();
    checkEq(horn->chargeCapNow(), 8, "level 6 -> chargeCap 8");
}

void testHornCharge() {
    const spd::Ref<TestHorn> horn = spd::makeRef<TestHorn>();
    const spd::Ref<hero_ns::Hero> hero = spd::makeRef<hero_ns::Hero>();

    horn->charge(hero.get(), 3.0f);  // 0.75
    checkEq(horn->chargeNow(), 0, "0.75 partial is no charge");
    checkNear(horn->partialNow(), 0.75f, "partial 0.75");

    horn->charge(hero.get(), 2.0f);  // +0.5 -> 1.25 -> one charge
    checkEq(horn->chargeNow(), 1, "partial rolls into a charge");
    checkNear(horn->partialNow(), 0.25f, "remainder 0.25");

    horn->setCharge(horn->chargeCapNow());
    horn->setPartial(0.5f);
    horn->charge(hero.get(), 100.0f);
    checkEq(horn->chargeNow(), 5, "full horn gains nothing");
    checkNear(horn->partialNow(), 0.5f, "full horn keeps partial");
}

void testHornRecharge() {
    Fixture env;
    const spd::Ref<TestHorn> horn = spd::makeRef<TestHorn>();
    const spd::Ref<artifacts::Artifact::ArtifactBuff> passive =
        horn->passiveBuff();
    const spd::Ref<artifacts::HornOfPlenty::hornRecharge> recharge =
        std::static_pointer_cast<artifacts::HornOfPlenty::hornRecharge>(passive);
    check(recharge != nullptr, "passive is hornRecharge");
    check(recharge->horn_ == horn.get(), "buff points at its horn");
    checkStr(spd::String(recharge->javaClassName()), kHornRecharge,
             "hornRecharge name through the instance");
    recharge->attachTo(*env.hero);
    check(recharge->target == env.hero.get(), "buff targets the hero");

    // 450 * 0.1 * 0.25 / 90 = 0.125 at level 0.
    recharge->gainCharge(0.1f);
    checkNear(horn->partialNow(), 0.125f, "gainCharge adds the curve");

    horn->setPartial(0.9f);
    recharge->gainCharge(0.1f);  // 1.025 -> one charge, 0.025 left
    checkEq(horn->chargeNow(), 1, "gainCharge rolls over");
    checkNear(horn->partialNow(), 0.025f, "gainCharge remainder");

    // Cursed: no gain, no reset.
    horn->cursed = true;
    horn->setPartial(0.5f);
    recharge->gainCharge(0.1f);
    checkNear(horn->partialNow(), 0.5f, "cursed horn gains nothing");
    horn->cursed = false;

    // MagicImmune suppresses the gain.
    const spd::Ref<FakeMagicImmune> immune = spd::makeRef<FakeMagicImmune>();
    immune->attachTo(*env.hero);
    horn->setPartial(0.5f);
    recharge->gainCharge(0.1f);
    checkNear(horn->partialNow(), 0.5f, "MagicImmune suppresses the gain");
    immune->detach();

    // Full: the partial charge is discarded.
    horn->setCharge(horn->chargeCapNow());
    horn->setPartial(0.5f);
    recharge->gainCharge(0.1f);
    checkNear(horn->partialNow(), 0.0f, "full horn discards partial");
}

void testHornFoodValue() {
    const spd::Ref<TestHorn> horn = spd::makeRef<TestHorn>();

    // A plain food is worth its 300 energy: exactly one upgrade.
    const spd::Ref<food_ns::Food> ration = spd::makeRef<food_ns::Food>();
    horn->gainFoodValue(*ration);
    checkEq(horn->level(), 1, "300 energy upgrades once");
    checkEq(storedFoodEnergyNow(*horn), 0, "stored energy consumed");

    // 150 energy stays stored (no upgrade yet).
    setStoredFoodEnergy(*horn, 0);
    horn->setPartial(0.0f);
    spd::Ref<food_ns::Food> half = spd::makeRef<food_ns::Food>();
    half->energy = 150.0f;
    horn->gainFoodValue(*half);
    checkEq(horn->level(), 1, "150 energy does not upgrade");
    checkEq(storedFoodEnergyNow(*horn), 150, "150 energy stored");

    // PhantomMeat is a Food: energy 450 + HUNGRY/2 = 600 total added to the
    // 150 already stored (750) -> two upgrades and 150 left.
    const spd::Ref<food_ns::PhantomMeat> meat =
        spd::makeRef<food_ns::PhantomMeat>();
    horn->gainFoodValue(*meat);
    checkEq(horn->level(), 3, "PhantomMeat upgrades twice");
    checkEq(storedFoodEnergyNow(*horn), 150, "PhantomMeat leaves 150 stored");

    // At max level nothing is stored.
    horn->level(10);
    setStoredFoodEnergy(*horn, 0);
    horn->gainFoodValue(*ration);
    checkEq(storedFoodEnergyNow(*horn), 0, "max-level horn ignores food");
}

void testHornEat() {
    Fixture env;
    const spd::Ref<TestHorn> horn = spd::makeRef<TestHorn>();
    env.hero->belongings.misc_ = horn;
    horn->setCharge(3);

    // Put the hero at hunger 200 (affectHunger(-200) raises the meter).
    const spd::Ref<buffs_ns::Hunger> hunger =
        buffs_ns::Buff::affect<buffs_ns::Hunger>(env.hero,
                                                "com.shatteredpixel."
                                                "shatteredpixeldungeon.actors."
                                                "buffs.Hunger");
    hunger->affectHunger(-200.0f);
    checkEq(hunger->hunger(), 200, "hunger set to 200");

    const int32_t eatenBefore = spdn::Statistics::foodEaten;

    // EAT uses max(1, 200/90) = 2 charges (integer division).
    horn->execute(env.hero.get(), spd::String(artifacts::HornOfPlenty::AC_EAT));
    checkEq(horn->chargeNow(), 1, "EAT spends the food-derived charges");
    checkEq(spdn::Statistics::foodEaten, eatenBefore + 1, "foodEaten counts");
    // 2 charges * 90 satiety = 180 satisfied, from 200 -> 20.
    checkEq(hunger->hunger(), 20, "hunger reduced by 180");

    // SNACK always uses exactly one charge.
    horn->setCharge(2);
    hunger->affectHunger(-180.0f);  // back to 200
    horn->execute(env.hero.get(),
                  spd::String(artifacts::HornOfPlenty::AC_SNACK));
    checkEq(horn->chargeNow(), 1, "SNACK spends one charge");
    checkEq(hunger->hunger(), 110, "SNACK satisfies 90");

    horn->setCurrent(nullptr);
}

void testHornActionsAndDesc() {
    Fixture env;
    const spd::Ref<TestHorn> horn = spd::makeRef<TestHorn>();

    spd::ArrayList<spd::String> actions = horn->actions(env.hero.get());
    checkEq(actions.size(), 3, "unequipped horn: DROP/THROW/EQUIP");

    env.hero->belongings.misc_ = horn;
    horn->setCharge(1);
    actions = horn->actions(env.hero.get());
    checkEq(actions.size(), 6,
            "equipped charged horn: +UNEQUIP+SNACK+EAT+STORE");
    checkEq(actions.get(2).equals("UNEQUIP") ? 1 : 0, 1, "action UNEQUIP");
    checkEq(actions.get(3).equals("SNACK") ? 1 : 0, 1, "action SNACK");
    checkEq(actions.get(4).equals("EAT") ? 1 : 0, 1, "action EAT");
    checkEq(actions.get(5).equals("STORE") ? 1 : 0, 1, "action STORE");

    horn->setCharge(0);
    actions = horn->actions(env.hero.get());
    checkEq(actions.size(), 4, "no SNACK/EAT without charge, STORE remains");
    checkEq(actions.get(3).equals("STORE") ? 1 : 0, 1,
            "STORE is the remaining extra");

    horn->cursed = true;
    actions = horn->actions(env.hero.get());
    checkEq(actions.size(), 3, "cursed horn: no STORE");
    horn->cursed = false;

    // desc(): the hint below the cap, the cursed text when cursed.
    horn->level(1);
    checkContains(horn->desc(), "Perhaps there is a way",
                  "uncursed desc hint");
    horn->cursed = true;
    checkContains(horn->desc(), "cursed horn", "cursed desc");
    horn->cursed = false;
    horn->level(10);
    const spd::String plain = horn->desc();
    check(!plain.contains("Perhaps there is a way"),
          "max-level desc has no hint");

    // Selector decisions.
    check(horn->itemSelectable(*spd::makeRef<food_ns::Food>()),
          "food is selectable");
    check(!horn->itemSelectable(*spd::makeRef<items_ns::Item>()),
          "plain item is not selectable");
    checkStr(horn->textPrompt(), "Select some food", "selector prompt");

    // The selector's store path: a stacked food feeds the horn and is split
    // (one item leaves the stack).
    horn->level(0);
    const spd::Ref<food_ns::Food> stack = spd::makeRef<food_ns::Food>();
    stack->quantity(2);
    horn->onSelectFood(stack.get());
    checkEq(stack->quantity(), 1, "stored food loses one item");
    checkEq(horn->level(), 1, "stored food energy upgrades the horn");
}

void testHornBundle() {
    const spd::Ref<TestHorn> horn = spd::makeRef<TestHorn>();
    horn->levelKnown = true;
    horn->cursedKnown = true;
    horn->upgrade();  // level 1, chargeCap 5
    horn->setCharge(4);
    horn->setPartial(0.5f);
    horn->setExp(7);
    setStoredFoodEnergy(*horn, 150);

    spd::Bundle saved;
    horn->storeInBundle(saved);

    const std::vector<std::string> want = {
        "quantity", "level",   "levelKnown", "cursed",
        "cursedKnown", "kept_lost", "exp",   "charge",
        "partialcharge", "stored"};
    check(saved.getKeys() == want, "horn save keys and order");
    checkEq(saved.getInt("exp"), 7, "horn saved exp");
    checkEq(saved.getInt("charge"), 4, "horn saved charge");
    checkNear(saved.getFloat("partialcharge"), 0.5f, "horn saved partial");
    checkEq(saved.getInt("stored"), 150, "horn saved stored energy");

    const spd::Ref<TestHorn> restored = spd::makeRef<TestHorn>();
    spd::Bundle copy = saved;
    restored->restoreFromBundle(copy);
    checkEq(restored->level(), 1, "horn restored level");
    checkEq(restored->chargeCapNow(), 5, "horn restored cap");
    checkEq(restored->chargeNow(), 4, "horn restored charge");
    checkNear(restored->partialNow(), 0.5f, "horn restored partial");
    checkEq(storedFoodEnergyNow(*restored), 150, "horn restored stored energy");
}

// ---------------------------------------------------------------------------
// MasterThievesArmband
// ---------------------------------------------------------------------------

void testArmbandIdentity() {
    artifacts::MasterThievesArmband armband;
    checkStr(spd::String(armband.javaClassName()), kArmband,
             "armband javaClassName");
    check(armband.isInstanceOf(kArmband), "armband is itself");
    check(armband.isInstanceOf(kArtifact), "armband is Artifact");
    check(armband.isInstanceOf(kItem), "armband is Item");
    check(!armband.isInstanceOf(kBuff), "armband is not a Buff");

    checkStr(messages::Messages::get(armband.messageClass(), "name"),
             "master thieves' armband", "Messages: armband name");
    checkStr(messages::Messages::get(armband.messageClass(), "ac_steal"),
             "STEAL", "Messages: ac_steal");

    // Thievery -> ArtifactBuff -> Buff.
    const spd::Ref<artifacts::MasterThievesArmband::Thievery> thievery =
        spd::makeRef<artifacts::MasterThievesArmband::Thievery>();
    checkStr(spd::String(thievery->javaClassName()), kThievery,
             "Thievery javaClassName");
    check(thievery->isInstanceOf(kThievery), "Thievery is itself");
    check(thievery->isInstanceOf(kArtifactBuff), "Thievery is ArtifactBuff");
    check(thievery->isInstanceOf(kBuff), "Thievery is Buff");

    // StolenTracker -> CounterBuff -> Buff.
    const spd::Ref<artifacts::MasterThievesArmband::StolenTracker> tracker =
        spd::makeRef<artifacts::MasterThievesArmband::StolenTracker>();
    checkStr(spd::String(tracker->javaClassName()), kStolenTracker,
             "StolenTracker javaClassName");
    check(tracker->isInstanceOf(kStolenTracker), "tracker is itself");
    check(tracker->isInstanceOf(kCounterBuff), "tracker is CounterBuff");
    check(tracker->isInstanceOf(kBuff), "tracker is Buff");
    check(tracker->revivePersists, "tracker revivePersists");

    spd::Bundlable* const raw = spd::newInstance(kThievery);
    check(raw != nullptr, "registry constructs Thievery");
    if (raw != nullptr) {
        const spd::Ref<artifacts::MasterThievesArmband::Thievery> made(
            static_cast<artifacts::MasterThievesArmband::Thievery*>(raw));
        check(made->armband_ == nullptr, "registry-built Thievery has no owner");
    }
}

void testArmbandChargeAndUpgrade() {
    const spd::Ref<TestArmband> armband = spd::makeRef<TestArmband>();
    const spd::Ref<hero_ns::Hero> hero = spd::makeRef<hero_ns::Hero>();

    checkEq(armband->level(), 0, "armband level 0");
    checkEq(armband->chargeNow(), 0, "armband charge 0");
    checkEq(armband->chargeCapNow(), 5, "armband cap 5");
    checkStr(armband->defaultAction(), "STEAL", "armband default STEAL");

    armband->charge(hero.get(), 10.0f);  // 0.1*10 = 1
    checkEq(armband->chargeNow(), 1, "armband charge rolls over");
    checkNear(armband->partialNow(), 0.0f, "armband partial consumed");

    armband->charge(hero.get(), 100.0f);
    checkEq(armband->chargeNow(), 5, "armband clamps to the cap");
    checkNear(armband->partialNow(), 0.0f, "armband full resets partial");

    armband->cursed = true;
    armband->setCharge(0);
    armband->charge(hero.get(), 100.0f);
    checkEq(armband->chargeNow(), 0, "cursed armband gains nothing");
    armband->cursed = false;

    // upgrade(): the cap is computed from the PRE-upgrade level.
    armband->setChargeCap(5);
    armband->upgrade();
    checkEq(armband->level(), 1, "armband upgrade level");
    checkEq(armband->chargeCapNow(), 5, "level 0 -> (0+1)/2 = 0, cap 5");
    armband->upgrade();
    checkEq(armband->chargeCapNow(), 6, "level 1 -> (1+1)/2 = 1, cap 6");

    // Prompt.
    checkStr(armband->prompt(), "Choose an enemy to target",
             "armband prompt");
}

void testThievery() {
    Fixture env;
    const spd::Ref<TestArmband> armband = spd::makeRef<TestArmband>();
    const spd::Ref<artifacts::MasterThievesArmband::Thievery> thievery =
        std::static_pointer_cast<artifacts::MasterThievesArmband::Thievery>(
            armband->passiveBuff());
    check(thievery->armband_ == armband.get(), "Thievery owner");
    thievery->attachTo(*env.hero);

    // gainCharge: (3 + 0.15*level) * levelPortion, strict `>` rollover.
    armband->setCharge(0);
    armband->setPartial(0.0f);
    thievery->gainCharge(1.0f / 3.0f);  // exactly 1.0 -> no rollover
    checkEq(armband->chargeNow(), 0, "exactly 1.0 partial does not roll over");
    checkNear(armband->partialNow(), 1.0f, "partial stays at 1.0");
    thievery->gainCharge(0.1f);  // 1.3 -> one charge, 0.3 left
    checkEq(armband->chargeNow(), 1, "gain above 1 rolls over");
    checkNear(armband->partialNow(), 0.3f, "gain remainder");

    armband->cursed = true;
    armband->setPartial(0.5f);
    thievery->gainCharge(0.1f);
    checkNear(armband->partialNow(), 0.5f, "cursed gain is a no-op");
    armband->cursed = false;

    // act(): with no gold the gold drain is Java's false condition.
    spdn::Dungeon::gold = 0;
    thievery->act();
    checkEq(spdn::Dungeon::gold, 0, "act leaves zero gold");
    checkNear(thievery->cooldown(), 1.0f, "act spends one TICK");

    // steal(): a value-10 item needs one charge at level 0 and the chance is
    // 10/10 = 1, so Random.Float() <= 1 always succeeds.
    const spd::Ref<ProbeItem> cheap = spd::makeRef<ProbeItem>(10);
    armband->setCharge(3);
    armband->setExp(0);
    checkEq(thievery->chargesToUse(*cheap), 1, "one charge for value 10");
    checkNear(thievery->stealChance(*cheap), 1.0f, "steal chance clamps to 1");
    check(thievery->steal(*cheap), "steal succeeds");
    checkEq(armband->chargeNow(), 2, "steal spends the charge");
    checkEq(armband->expNow(), 4, "steal grants exp");

    // Enough exp upgrades once exp crosses 10 + round(3.33*level).
    armband->setExp(9);
    check(thievery->steal(*cheap), "second steal succeeds");
    checkEq(armband->level(), 1, "steal levels the armband up");
    checkEq(armband->expNow(), 3, "level-up exp remainder (13 - 10)");

    // chargesToUse is bounded by the current charge.
    armband->setCharge(1);
    const spd::Ref<ProbeItem> expensive = spd::makeRef<ProbeItem>(1000);
    checkEq(thievery->chargesToUse(*expensive), 1,
            "chargesToUse stops at the available charge");

    // StolenTracker bookkeeping.
    const spd::Ref<artifacts::MasterThievesArmband::StolenTracker> tracker =
        spd::makeRef<artifacts::MasterThievesArmband::StolenTracker>();
    check(!tracker->itemWasStolen(), "tracker starts empty");
    tracker->setItemStolen(false);
    check(!tracker->itemWasStolen(), "false records nothing");
    tracker->setItemStolen(true);
    check(tracker->itemWasStolen(), "true counts up");

    spd::Bundle b;
    tracker->storeInBundle(b);
    check(b.contains("count"), "tracker saves its count");
    const spd::Ref<artifacts::MasterThievesArmband::StolenTracker> restored =
        spd::makeRef<artifacts::MasterThievesArmband::StolenTracker>();
    spd::Bundle copy = b;
    restored->restoreFromBundle(copy);
    check(restored->itemWasStolen(), "tracker count round-trips");
}

void testArmbandTargeting() {
    Fixture env;
    const spd::Ref<TestArmband> armband = spd::makeRef<TestArmband>();
    env.hero->pos = env.cell(2, 2);

    // execute(STEAL) with the armband in the misc slot sets curUser and
    // enables targeting (no GameScene exists, so the UI hook is a no-op).
    env.hero->belongings.misc_ = armband;
    armband->setCharge(3);
    armband->execute(env.hero.get(),
                     spd::String(artifacts::MasterThievesArmband::AC_STEAL));
    check(armband->usesTargeting, "STEAL enables targeting");

    // A null selection is Java's early return.
    armband->onSelectTarget(std::nullopt);

    // Non-adjacent target: no state change.
    armband->onSelectTarget(env.cell(7, 7));

    // Adjacent but empty cell: no state change.
    armband->onSelectTarget(env.cell(3, 2));

    // An adjacent ally: rejected by the alignment filter.
    const spd::Ref<ProbeMob> ally = spd::makeRef<ProbeMob>();
    ally->pos = env.cell(3, 2);
    ally->alignment = actors::Char::Alignment::ALLY;
    actors::Actor::add(ally);
    armband->onSelectTarget(env.cell(3, 2));

    // An adjacent enemy mob: the callback runs. The probe's loot chance is 0,
    // so it stops at the no-loot branch, but the charge/exp/debuff tail runs.
    const spd::Ref<ProbeMob> enemy = spd::makeRef<ProbeMob>();
    enemy->pos = env.cell(2, 3);
    enemy->fieldOfView.assign(env.level->length(), 1);
    actors::Actor::add(enemy);
    armband->setCharge(3);
    armband->setExp(0);
    armband->onSelectTarget(env.cell(2, 3));
    checkEq(armband->chargeNow(), 2, "steal attempt spends one charge");
    check(armband->expNow() >= 3, "steal attempt grants exp");
    check(enemy->buff("com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
                      "Blindness") != nullptr,
          "steal attempt blinds the target");
    check(enemy->buff("com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
                      "Cripple") != nullptr,
          "steal attempt cripples the target");

    armband->setCurrent(nullptr);
}

void testArmbandBundle() {
    const spd::Ref<TestArmband> armband = spd::makeRef<TestArmband>();
    armband->levelKnown = true;
    armband->cursedKnown = true;
    armband->upgrade();  // level 1, cap 5
    armband->setCharge(3);
    armband->setPartial(0.25f);
    armband->setExp(9);

    spd::Bundle saved;
    armband->storeInBundle(saved);
    const std::vector<std::string> want = {
        "quantity", "level",   "levelKnown", "cursed",
        "cursedKnown", "kept_lost", "exp",   "charge",
        "partialcharge"};
    check(saved.getKeys() == want, "armband save keys and order");

    const spd::Ref<TestArmband> restored = spd::makeRef<TestArmband>();
    spd::Bundle copy = saved;
    restored->restoreFromBundle(copy);
    checkEq(restored->level(), 1, "armband restored level");
    checkEq(restored->chargeCapNow(), 5, "armband restored cap");
    checkEq(restored->chargeNow(), 3, "armband restored charge");
    checkEq(restored->expNow(), 9, "armband restored exp");
    checkNear(restored->partialNow(), 0.25f, "armband restored partial");
}

// ---------------------------------------------------------------------------
// LloydsBeacon
// ---------------------------------------------------------------------------

void testBeaconIdentity() {
    artifacts::LloydsBeacon beacon;
    checkStr(spd::String(beacon.javaClassName()), kBeacon,
             "beacon javaClassName");
    check(beacon.isInstanceOf(kBeacon), "beacon is itself");
    check(beacon.isInstanceOf(kArtifact), "beacon is Artifact");
    check(beacon.isInstanceOf(kItem), "beacon is Item");
    check(!beacon.isInstanceOf(kBuff), "beacon is not a Buff");

    checkStr(messages::Messages::get(beacon.messageClass(), "name"),
             "lloyd's beacon", "Messages: beacon name");
    checkStr(messages::Messages::get(beacon.messageClass(), "ac_zap"),
             "ZAP", "Messages: ac_zap");
    checkStr(messages::Messages::get(beacon.messageClass(), "ac_set"),
             "SET", "Messages: ac_set");
    checkStr(messages::Messages::get(beacon.messageClass(), "ac_return"),
             "RETURN", "Messages: ac_return");
    checkStr(beacon.prompt(), "Choose a location to zap.",
             "Messages: beacon prompt");

    const spd::Ref<artifacts::LloydsBeacon::beaconRecharge> recharge =
        spd::makeRef<artifacts::LloydsBeacon::beaconRecharge>();
    checkStr(spd::String(recharge->javaClassName()), kBeaconRecharge,
             "beaconRecharge javaClassName");
    check(recharge->isInstanceOf(kBeaconRecharge), "beaconRecharge is itself");
    check(recharge->isInstanceOf(kArtifactBuff),
          "beaconRecharge is ArtifactBuff");
    check(recharge->isInstanceOf(kBuff), "beaconRecharge is Buff");

    spd::Bundlable* const raw = spd::newInstance(kBeaconRecharge);
    check(raw != nullptr, "registry constructs beaconRecharge");
    if (raw != nullptr) {
        const spd::Ref<artifacts::LloydsBeacon::beaconRecharge> made(
            static_cast<artifacts::LloydsBeacon::beaconRecharge*>(raw));
        check(made->beacon_ == nullptr,
              "registry-built beaconRecharge has no owner");
    }
}

void testBeaconSetReturn() {
    Fixture env;
    const spd::Ref<TestBeacon> beacon = spd::makeRef<TestBeacon>();
    env.hero->pos = env.cell(2, 2);

    checkEq(beacon->level(), 0, "beacon level 0");
    checkEq(beacon->levelCapNow(), 3, "beacon levelCap 3");
    checkEq(beacon->chargeCapNow(), 3, "beacon cap 3 + level");
    checkStr(beacon->defaultAction(), "ZAP", "beacon default ZAP");
    check(beacon->usesTargeting, "beacon uses targeting");
    checkEq(beacon->returnDepth, -1, "beacon returnDepth -1");
    checkEq(beacon->returnPos, 0, "beacon returnPos 0");

    spd::ArrayList<spd::String> actions = beacon->actions(env.hero.get());
    checkEq(actions.size(), 5, "beacon actions: DROP/THROW/EQUIP/ZAP/SET");

    env.hero->belongings.misc_ = beacon;
    beacon->execute(env.hero.get(),
                    spd::String(artifacts::LloydsBeacon::AC_SET));
    checkEq(beacon->returnDepth, 1, "SET records the depth");
    checkEq(beacon->returnPos, env.cell(2, 2), "SET records the position");
    actions = beacon->actions(env.hero.get());
    checkEq(actions.size(), 6, "RETURN is offered after SET");

    // Same-depth RETURN: the hero appears on the recorded cell and a mob
    // standing there is displaced to a free neighbour.
    env.hero->pos = env.cell(6, 6);
    const spd::Ref<ProbeMob> squatter = spd::makeRef<ProbeMob>();
    squatter->pos = env.cell(2, 2);
    env.level->mobs.add(squatter);
    spdn::Dungeon::setObserveHookForTest(&countObserve);
    g_observed = 0;
    beacon->execute(env.hero.get(),
                    spd::String(artifacts::LloydsBeacon::AC_RETURN));
    checkEq(env.hero->pos, env.cell(2, 2), "RETURN teleports the hero");
    check(squatter->pos != env.cell(2, 2), "squatting mob displaced");
    checkEq(g_observed, 1, "RETURN observes exactly once");

    // upgrade(): capped at levelCap, chargeCap++ while below.
    beacon->upgrade();
    checkEq(beacon->level(), 1, "beacon upgrade level");
    checkEq(beacon->chargeCapNow(), 4, "beacon upgrade raises the cap");
    beacon->upgrade();
    beacon->upgrade();
    checkEq(beacon->level(), 3, "beacon reaches the cap");
    beacon->upgrade();
    checkEq(beacon->level(), 3, "beacon upgrade stops at levelCap");
    checkEq(beacon->chargeCapNow(), 6, "beacon cap counted each upgrade");

    // desc(): the set-location line.
    checkContains(beacon->desc(), "This beacon was set",
                  "beacon desc carries the set location");

    beacon->setCurrent(nullptr);
}

void testBeaconZap() {
    Fixture env;
    // Dungeon.hero stays null: Dungeon.scalingDepth() refuses with a hero, and
    // the zapper reads it. curUser is the standalone hero instead.
    spdn::Dungeon::hero = nullptr;
    const spd::Ref<hero_ns::Hero> hero = env.hero;
    hero->pos = env.cell(2, 2);
    const spd::Ref<TestBeacon> beacon = spd::makeRef<TestBeacon>();
    beacon->setCurrent(hero.get());
    beacon->setCharge(3);
    spdn::Dungeon::depth = 1;

    const spd::Ref<ProbeMob> mob = spd::makeRef<ProbeMob>();
    mob->pos = env.cell(2, 5);
    mob->state = mob->HUNTING;
    actors::Actor::add(mob);
    spdn::Dungeon::level->mobs.add(mob);

    beacon->onSelectZap(env.cell(2, 5));
    checkEq(beacon->chargeNow(), 2, "zap spends one charge below depth 21");
    check(mob->pos != env.cell(2, 5), "zapped mob is relocated");
    check(mob->state == mob->WANDERING, "hunting mob resets to wandering");
    check(spdn::Dungeon::level->passable[static_cast<size_t>(mob->pos)] != 0,
          "mob lands on a passable cell");

    // Deep levels spend two charges.
    spdn::Dungeon::depth = 21;
    beacon->setCharge(3);
    mob->state = mob->HUNTING;
    beacon->onSelectZap(env.cell(3, 3));
    checkEq(beacon->chargeNow(), 1, "zap spends two charges past depth 20");
    spdn::Dungeon::depth = 1;

    // A null selection is Java's early return.
    beacon->setCharge(3);
    beacon->onSelectZap(std::nullopt);
    checkEq(beacon->chargeNow(), 3, "null selection spends nothing");

    beacon->setCurrent(nullptr);
}

void testBeaconRecharge() {
    Fixture env;
    const spd::Ref<TestBeacon> beacon = spd::makeRef<TestBeacon>();
    const spd::Ref<artifacts::LloydsBeacon::beaconRecharge> recharge =
        std::static_pointer_cast<artifacts::LloydsBeacon::beaconRecharge>(
            beacon->passiveBuff());
    check(recharge->beacon_ == beacon.get(), "recharge owner");
    recharge->attachTo(*env.hero);

    // charge 0 / cap 3: partial += 1/(100 - 3*10) = 1/70.
    beacon->setCharge(0);
    beacon->setPartial(0.0f);
    check(recharge->act(), "recharge act returns true");
    checkNear(beacon->partialNow(), 1.0f / 70.0f, "recharge adds 1/70");
    checkNear(recharge->cooldown(), 1.0f, "recharge spends one TICK");

    // A near-full partial rolls into exactly one charge.
    beacon->setPartial(0.99f);
    recharge->act();
    checkEq(beacon->chargeNow(), 1, "recharge rolls over");

    // Full: no partial reset (Java has no else here).
    beacon->setCharge(beacon->chargeCapNow());
    beacon->setPartial(0.5f);
    recharge->act();
    checkNear(beacon->partialNow(), 0.5f,
              "full beacon keeps its partial (Java has no reset)");

    // LockedFloor off: the regen gate suppresses the gain.
    const spd::Ref<buffs_ns::LockedFloor> lock =
        buffs_ns::Buff::affect<buffs_ns::LockedFloor>(env.hero,
                                                     "com.shatteredpixel."
                                                     "shatteredpixeldungeon."
                                                     "actors.buffs.LockedFloor");
    lock->removeTime(1000.0f);
    check(!lock->regenOn(), "LockedFloor regen is off");
    beacon->setCharge(0);
    beacon->setPartial(0.0f);
    recharge->act();
    checkNear(beacon->partialNow(), 0.0f, "no regen gain while locked off");
    lock->detach();
}

// A beaconRecharge that can set its actor time (Actor::spend is protected,
// exposed the way Actor.h says tests should).
class TimeSettableRecharge
    : public artifacts::LloydsBeacon::beaconRecharge {
public:
    void spendTime(float time) { spend(time); }
};

void testBeaconBundle() {
    const spd::Ref<TestBeacon> beacon = spd::makeRef<TestBeacon>();
    beacon->levelKnown = true;
    beacon->cursedKnown = true;
    beacon->upgrade();
    beacon->setCharge(2);
    beacon->setPartial(0.5f);
    beacon->returnDepth = 3;
    beacon->returnPos = 42;

    spd::Bundle saved;
    beacon->storeInBundle(saved);
    const std::vector<std::string> want = {
        "quantity", "level",   "levelKnown", "cursed",
        "cursedKnown", "kept_lost", "exp",   "charge",
        "partialcharge", "depth", "pos"};
    check(saved.getKeys() == want, "beacon save keys and order");
    checkEq(saved.getInt("depth"), 3, "beacon saved depth");
    checkEq(saved.getInt("pos"), 42, "beacon saved pos");

    const spd::Ref<TestBeacon> restored = spd::makeRef<TestBeacon>();
    spd::Bundle copy = saved;
    restored->restoreFromBundle(copy);
    checkEq(restored->returnDepth, 3, "beacon restored depth");
    checkEq(restored->returnPos, 42, "beacon restored pos");
    checkEq(restored->chargeNow(), 2, "beacon restored charge");
    checkEq(restored->level(), 1, "beacon restored level");

    // With no position recorded only the depth is written.
    const spd::Ref<TestBeacon> unset = spd::makeRef<TestBeacon>();
    spd::Bundle b2;
    unset->storeInBundle(b2);
    check(b2.contains("depth"), "unset beacon writes depth");
    check(!b2.contains("pos"), "unset beacon skips pos");

    // The nested recharge buff round-trips through the registry.
    const spd::Ref<TimeSettableRecharge> recharge =
        spd::makeRef<TimeSettableRecharge>();
    recharge->spendTime(3.0f);
    const float savedCooldown = recharge->cooldown();
    spd::Bundle b3;
    recharge->storeInBundle(b3);
    b3.putString("__className", kBeaconRecharge);
    spd::Bundle parent;
    parent.putBundle("b", b3);
    spd::Bundlable* const raw = parent.get("b");
    check(raw != nullptr, "recharge restores through the registry");
    if (raw != nullptr) {
        const spd::Ref<artifacts::LloydsBeacon::beaconRecharge> made(
            static_cast<artifacts::LloydsBeacon::beaconRecharge*>(raw));
        checkNear(made->cooldown(), savedCooldown,
                  "recharge cooldown round-trips");
    }
}

}  // namespace

int main() {
    testHornIdentity();
    testHornConstructorAndLevel();
    testHornCharge();
    testHornRecharge();
    testHornFoodValue();
    testHornEat();
    testHornActionsAndDesc();
    testHornBundle();

    testArmbandIdentity();
    testArmbandChargeAndUpgrade();
    testThievery();
    testArmbandTargeting();
    testArmbandBundle();

    testBeaconIdentity();
    testBeaconSetReturn();
    testBeaconZap();
    testBeaconRecharge();
    testBeaconBundle();

    if (g_failures == 0) {
        std::printf("test_artifacts_b: all %d checks passed\n", g_checks);
        return 0;
    }
    std::fprintf(stderr, "test_artifacts_b: %d of %d checks FAILED\n",
                 g_failures, g_checks);
    return 1;
}
