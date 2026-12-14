// Unit tests for items.artifacts.HolyTome and TomeRecharge
// (src/game/.../items/artifacts/HolyTome.{h,cpp}).
//
// WHAT THIS PINS:
//  1. Identity: the JVM binary names, registry resolution/newInstance, the
//     isInstanceOf chains HolyTome -> Artifact -> KindofMisc -> EquipableItem
//     -> Item and TomeRecharge -> ArtifactBuff -> Buff, and the Messages
//     chains (including the real HolyTome text).
//  2. The Java instance initializer: exp 0, levelCap 10, charge = chargeCap =
//     min(level+3, 10) = 3, CAST default action, unique, not a bones item;
//     upgrade() raises the charge cap (capped at 10) and the level.
//  3. actions(): DROP/THROW/EQUIP, UNEQUIP once equipped, CAST only when
//     equipped (or Light Reading), uncursed and not Magic-Immune.
//  4. charge()/directCharge(): the Light Reading off-hand factor, the equipped
//     factor, curses, the cap clamp and the partial-charge rollover.
//  5. spendCharge(): charge rollover, the level-difference exp curve (both
//     branches, including the level>=7 penalty) and the level-up bookkeeping.
//  6. TomeRecharge: the 1/(45-missing) recharge tick, the level>7 penalty,
//     the partial rollover, the full-charge reset, cursed/MagicImmune reset,
//     LockedFloor's regenOn() gate, the TICK spend and the indicator colour.
//  7. execute(CAST)'s non-window branches (unequipped, cursed): no charge or
//     buff changes. The WndClericSpells branch is a guarded UI hook and is
//     only a no-op while no GameScene exists.
//  8. The Bundle round trip: Artifact's keys (exp/charge/partialcharge) after
//     Item's, registry restore, and the ignored "quick_cls" key.
//
// ClericSpell is unported: canCast() is exercised only through its ported
// short-circuit conditions (which return false before touching the spell),
// and the spell-dependent hooks are not called. doUnequip()/collect() reach
// EquipableItem/Item loud stubs and are not called.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/LockedFloor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/Artifact.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/HolyTome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace artifacts = spdn::items::artifacts;
namespace hero_ns = spdn::actors::hero;
namespace buffs_ns = spdn::actors::buffs;
namespace messages = spdn::messages;

const char* const kName =
    "com.shatteredpixel.shatteredpixeldungeon.items.artifacts.HolyTome";
const char* const kTomeRecharge =
    "com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
    "HolyTome$TomeRecharge";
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
    if (diff > 1e-6f) {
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

// Dungeon::heroChar() reads Dungeon.hero as a Char. This Hero IS a Char, so
// the provider simply hands back the one the test installed; without it
// heroChar() refuses loudly once Dungeon::hero is non-null.
spdn::actors::Char* heroProvider() {
    return spdn::Dungeon::hero.get();
}

// A blank world: no hero, an empty scheduler. The Hero is Ref-owned because
// Buff::attachTo needs a shared target.
struct World {
    spd::Ref<hero_ns::Hero> hero;

    World() {
        spdn::Dungeon::setHeroCharProvider(nullptr);
        spdn::Dungeon::hero = nullptr;
        spdn::actors::Actor::clear();
        hero = spd::makeRef<hero_ns::Hero>();
        spdn::Dungeon::hero = hero;
        spdn::Dungeon::setHeroCharProvider(&heroProvider);
    }
    ~World() {
        spdn::Dungeon::setHeroCharProvider(nullptr);
        spdn::Dungeon::hero = nullptr;
    }
};

// A stand-in for the unported MagicImmune: buff(Class) is an exact
// javaClassName() match, so this is the one buff a ported body can see as
// MagicImmune.
class FakeMagicImmune : public buffs_ns::Buff {
public:
    const char* javaClassName() const override { return kMagicImmune; }
};

// The protected Artifact state, exposed for assertions only.
class TestHolyTome : public artifacts::HolyTome {
public:
    int chargeNow() const { return charge_; }
    void setCharge(int value) { charge_ = value; }
    int chargeCapNow() const { return chargeCap; }
    float partialNow() const { return partialCharge; }
    void setPartial(float value) { partialCharge = value; }
    int expNow() const { return exp; }
    void setExp(int value) { exp = value; }
    int levelCapNow() const { return levelCap; }
    int cooldownNow() const { return cooldown; }
    spd::Ref<artifacts::Artifact::ArtifactBuff> passiveNow() const {
        return passiveBuff_;
    }
};

bool hasAction(const spd::ArrayList<spd::String>& actions,
               const char* wanted) {
    for (int i = 0; i < actions.size(); ++i) {
        if (actions.get(i).equals(wanted)) return true;
    }
    return false;
}

void giveLightReading(World& world) {
    world.hero->heroClass = hero_ns::HeroClass::CLERIC;
    hero_ns::talent::initClassTalents(*world.hero);
    world.hero->upgradeTalent(hero_ns::Talent::LIGHT_READING);
}

// ---------------------------------------------------------------------------
// Identity, registry, Messages
// ---------------------------------------------------------------------------
void testIdentity() {
    artifacts::HolyTome tome;
    checkStr(spd::String(tome.javaClassName()), kName, "javaClassName");

    check(tome.isInstanceOf(kName), "isInstanceOf HolyTome");
    check(tome.isInstanceOf(kArtifact), "isInstanceOf Artifact");
    check(tome.isInstanceOf(kKindofMisc), "isInstanceOf KindofMisc");
    check(tome.isInstanceOf(kEquipable), "isInstanceOf EquipableItem");
    check(tome.isInstanceOf(kItem), "isInstanceOf Item");
    check(!tome.isInstanceOf(kBuff), "not a Buff");

    const messages::MessageClass* c = tome.messageClass();
    check(c != nullptr, "messageClass non-null");
    if (c != nullptr) {
        check(std::string(c->name) == kName, "chain: HolyTome");
        c = c->superclass;
    }
    if (c != nullptr) {
        check(std::string(c->name) == kArtifact, "chain: Artifact");
        c = c->superclass;
    }
    if (c != nullptr) {
        check(std::string(c->name) == kKindofMisc, "chain: KindofMisc");
        c = c->superclass;
    }
    if (c != nullptr) {
        check(std::string(c->name) == kEquipable, "chain: EquipableItem");
        c = c->superclass;
    }
    if (c != nullptr) {
        check(std::string(c->name) == kItem, "chain: Item");
        c = c->superclass;
    }
    if (c != nullptr) {
        check(std::string(c->name) == "java.lang.Object", "chain: Object");
        check(c->superclass == nullptr, "chain: Object has no superclass");
    }

    // The nested buff chain is separate: TomeRecharge -> ArtifactBuff -> Buff.
    const spd::Ref<artifacts::HolyTome::TomeRecharge> recharge =
        spd::makeRef<artifacts::HolyTome::TomeRecharge>();
    checkStr(spd::String(recharge->javaClassName()), kTomeRecharge,
             "TomeRecharge javaClassName");
    check(recharge->isInstanceOf(kTomeRecharge), "recharge isInstanceOf itself");
    check(recharge->isInstanceOf(kArtifactBuff),
          "recharge isInstanceOf ArtifactBuff");
    check(recharge->isInstanceOf(kBuff), "recharge isInstanceOf Buff");

    const messages::MessageClass* bc = recharge->messageClass();
    check(bc != nullptr, "recharge messageClass non-null");
    if (bc != nullptr) {
        check(std::string(bc->name) == kTomeRecharge, "buff chain: TomeRecharge");
        bc = bc->superclass;
    }
    if (bc != nullptr) {
        check(std::string(bc->name) == kArtifactBuff, "buff chain: ArtifactBuff");
        bc = bc->superclass;
    }
    if (bc != nullptr) {
        check(std::string(bc->name) == kBuff, "buff chain: Buff");
    }

    // Real text through the chains.
    checkStr(messages::Messages::get(tome.messageClass(), "name"),
             "holy tome", "Messages: HolyTome.name");
    checkStr(messages::Messages::get(tome.messageClass(), "ac_cast"), "CAST",
             "Messages: HolyTome.ac_cast");
    checkStr(messages::Messages::get(tome.messageClass(), "cursed"),
             "You cannot use a cursed tome.", "Messages: HolyTome.cursed");
    checkStr(messages::Messages::get(tome.messageClass(), "no_spell"),
             "You're not able to cast that spell right now.",
             "Messages: HolyTome.no_spell");
    checkStr(messages::Messages::get(tome.messageClass(), "levelup"),
             "Your tome grows stronger!", "Messages: HolyTome.levelup");
    checkStr(
        messages::Messages::get(artifacts::Artifact::staticMessageClass(),
                                "need_to_equip"),
        "You need to equip your artifact to do that.",
        "Messages: Artifact.need_to_equip");

    // Registry: the class resolves and constructs.
    check(spd::findClass(kName) != nullptr, "registry resolves HolyTome");
    spd::Bundlable* const raw = spd::newInstance(kName);
    check(raw != nullptr, "newInstance(HolyTome)");
    if (raw != nullptr) {
        const spd::Ref<artifacts::HolyTome> made(
            static_cast<artifacts::HolyTome*>(raw));
        checkStr(spd::String(made->javaClassName()), kName,
                 "newInstance class");
    }
}

// ---------------------------------------------------------------------------
// Constructor fields, upgrade and status
// ---------------------------------------------------------------------------
void testConstructor() {
    const spd::Ref<TestHolyTome> tome = spd::makeRef<TestHolyTome>();

    checkEq(tome->level(), 0, "starts at level 0");
    checkEq(tome->chargeNow(), 3, "charge = min(level+3, 10)");
    checkEq(tome->chargeCapNow(), 3, "chargeCap = min(level+3, 10)");
    checkNear(tome->partialNow(), 0.0f, "partialCharge 0");
    checkEq(tome->expNow(), 0, "exp 0");
    checkEq(tome->levelCapNow(), 10, "levelCap 10");
    check(tome->unique, "unique");
    check(!tome->bones, "bones = false (overrides EquipableItem's true)");
    checkStr(tome->defaultAction(), "CAST", "default action CAST");
    check(!tome->isUpgradable(), "artifacts are not upgradable by scrolls");
    checkStr(tome->status(), "", "unidentified status is empty");

    tome->levelKnown = true;
    tome->cursedKnown = true;
    checkStr(tome->status(), "3/3", "status shows charge/chargeCap");

    tome->upgrade();
    checkEq(tome->level(), 1, "upgrade raises the level");
    checkEq(tome->chargeCapNow(), 4, "upgrade raises the charge cap");
    checkEq(tome->chargeNow(), 3, "upgrade does not refill charge");

    for (int i = 0; i < 12; ++i) tome->upgrade();
    checkEq(tome->chargeCapNow(), 10, "chargeCap stops at 10");
}

// ---------------------------------------------------------------------------
// actions()
// ---------------------------------------------------------------------------
void testActions() {
    World world;
    const spd::Ref<TestHolyTome> tome = spd::makeRef<TestHolyTome>();

    spd::ArrayList<spd::String> actions = tome->actions(world.hero.get());
    checkEq(actions.size(), 3, "unequipped: DROP, THROW, EQUIP");
    if (actions.size() == 3) {
        checkStr(actions.get(0), "DROP", "action 0");
        checkStr(actions.get(1), "THROW", "action 1");
        checkStr(actions.get(2), "EQUIP", "action 2");
    }
    check(!hasAction(actions, "CAST"), "no CAST while unequipped");

    world.hero->belongings.misc_ = tome;
    actions = tome->actions(world.hero.get());
    checkEq(actions.size(), 4, "equipped: +UNEQUIP +CAST");
    check(hasAction(actions, "UNEQUIP"), "equipped action is UNEQUIP");
    check(hasAction(actions, "CAST"), "equipped CAST offered");

    tome->cursed = true;
    actions = tome->actions(world.hero.get());
    check(!hasAction(actions, "CAST"), "no CAST while cursed");
    tome->cursed = false;

    // Light Reading offers CAST even unequipped. The tome must leave the
    // belongings first: upgrading the talent activates every held HolyTome.
    world.hero->belongings.misc_ = nullptr;
    giveLightReading(world);
    actions = tome->actions(world.hero.get());
    check(hasAction(actions, "CAST"), "Light Reading offers CAST unequipped");

    // MagicImmune suppresses it. The stand-in is exact-class matched.
    const spd::Ref<buffs_ns::Buff> immune = spd::makeRef<FakeMagicImmune>();
    world.hero->add(immune);
    actions = tome->actions(world.hero.get());
    check(!hasAction(actions, "CAST"), "no CAST while Magic-Immune");
    world.hero->remove(immune);

    // With both the talent and the equip, CAST is still offered.
    world.hero->belongings.misc_ = tome;
    actions = tome->actions(world.hero.get());
    check(hasAction(actions, "CAST"), "talent + equipped CAST offered");
    world.hero->belongings.misc_ = nullptr;
}

// ---------------------------------------------------------------------------
// charge() / directCharge()
// ---------------------------------------------------------------------------
void testCharge() {
    World world;
    const spd::Ref<TestHolyTome> tome = spd::makeRef<TestHolyTome>();
    tome->upgrade();  // level 1, chargeCap 4
    tome->setCharge(0);

    // No Light Reading points: the off-hand factor is 0.
    tome->charge(world.hero.get(), 16.0f);
    checkEq(tome->chargeNow(), 0, "no talent points -> no charge");
    checkNear(tome->partialNow(), 0.0f, "no partial charge");

    giveLightReading(world);  // 1 point

    // 0.25 * 16 * (0.75 * 1/3) = exactly 1 charge.
    tome->charge(world.hero.get(), 16.0f);
    checkEq(tome->chargeNow(), 1, "off-hand Light Reading charges");
    checkNear(tome->partialNow(), 0.0f, "partial rolled over");

    // Equipped: no off-hand penalty. 0.25 * 4 = 1.
    world.hero->belongings.misc_ = tome;
    tome->charge(world.hero.get(), 4.0f);
    checkEq(tome->chargeNow(), 2, "equipped charge has no penalty");

    // Cursed: nothing at all.
    tome->cursed = true;
    tome->charge(world.hero.get(), 100.0f);
    checkEq(tome->chargeNow(), 2, "cursed tome gains nothing");
    tome->cursed = false;

    // The cap clamp.
    tome->charge(world.hero.get(), 100.0f);
    checkEq(tome->chargeNow(), 4, "charge clamps to chargeCap");
    checkNear(tome->partialNow(), 0.0f, "cap resets partial");

    // directCharge: adds partial charges, rolls over, clamps at the cap.
    tome->setCharge(0);
    tome->setPartial(0.0f);
    tome->directCharge(1.5f);
    checkEq(tome->chargeNow(), 1, "directCharge rolls a whole charge");
    checkNear(tome->partialNow(), 0.5f, "directCharge keeps the remainder");
    tome->directCharge(100.0f);
    checkEq(tome->chargeNow(), 4, "directCharge clamps to chargeCap");
    checkNear(tome->partialNow(), 0.0f, "directCharge cap resets partial");
    tome->directCharge(1.0f);
    checkEq(tome->chargeNow(), 4, "directCharge at cap does nothing");

    world.hero->belongings.misc_ = nullptr;
}

// ---------------------------------------------------------------------------
// spendCharge()
// ---------------------------------------------------------------------------
void testSpendCharge() {
    World world;
    world.hero->lvl = 1;
    const spd::Ref<TestHolyTome> tome = spd::makeRef<TestHolyTome>();
    tome->setCharge(10);

    // diff 0: round(1 * 10 * 1.1^0) = 10.
    tome->spendCharge(1.0f);
    checkEq(tome->chargeNow(), 9, "one charge spent");
    checkEq(tome->expNow(), 10, "exp = round(10 * 1.1^0)");

    // Level 3, tome 0: diff 2 -> round(10 * 1.21) = 12.
    world.hero->lvl = 3;
    tome->spendCharge(1.0f);
    checkEq(tome->expNow(), 22, "exp = round(10 * 1.1^2)");

    // Level 0, tome 0: diff -1 -> round(10 * 0.75) = 8.
    world.hero->lvl = 0;
    tome->spendCharge(1.0f);
    checkEq(tome->expNow(), 30, "exp = round(10 * 0.75^1)");

    // Partial-charge rollover: 0.5 - 0.75 -> -0.25 -> charge-1, partial 0.75.
    tome->setPartial(0.5f);
    tome->spendCharge(0.75f);
    checkEq(tome->chargeNow(), 6, "partial underflow spends one charge");
    checkNear(tome->partialNow(), 0.75f, "partial underflow remainder");

    // Level 7 penalty: hero 15 is the target (1+2*7), then -1 for level>6,
    // so diff -1 -> round(10 * 0.75) = 8.
    const spd::Ref<TestHolyTome> tome7 = spd::makeRef<TestHolyTome>();
    for (int i = 0; i < 7; ++i) tome7->upgrade();
    tome7->setCharge(10);
    world.hero->lvl = 15;
    tome7->spendCharge(1.0f);
    checkEq(tome7->expNow(), 8, "level 7 penalty makes diff -1");

    // Level-up: exp 45 + round(0.5 * 10) = 50, upgrade, then exp -= level*50.
    const spd::Ref<TestHolyTome> tomeUp = spd::makeRef<TestHolyTome>();
    world.hero->lvl = 1;
    tomeUp->setCharge(3);
    tomeUp->setExp(45);
    tomeUp->setPartial(0.0f);
    tomeUp->spendCharge(0.5f);
    checkEq(tomeUp->level(), 1, "exp threshold upgrades");
    checkEq(tomeUp->chargeCapNow(), 4, "level-up raised the charge cap");
    checkEq(tomeUp->expNow(), 0, "exp -= new level * 50");

    // At levelCap nothing upgrades further (level 1 + 9 upgrades = 10).
    for (int i = 0; i < 9; ++i) tomeUp->upgrade();
    checkEq(tomeUp->level(), 10, "reached levelCap");
    tomeUp->setExp(10000);
    tomeUp->setCharge(10);
    tomeUp->spendCharge(1.0f);
    checkEq(tomeUp->level(), 10, "no upgrade past levelCap");
}

// ---------------------------------------------------------------------------
// TomeRecharge
// ---------------------------------------------------------------------------
void testTomeRecharge() {
    World world;
    world.hero->lvl = 1;
    const spd::Ref<TestHolyTome> tome = spd::makeRef<TestHolyTome>();
    world.hero->belongings.misc_ = tome;
    tome->setCharge(1);
    tome->setPartial(0.0f);

    tome->activate(world.hero.get());
    const spd::Ref<artifacts::HolyTome::TomeRecharge> recharge =
        std::static_pointer_cast<artifacts::HolyTome::TomeRecharge>(
            tome->passiveNow());
    check(recharge != nullptr, "activate installs TomeRecharge");
    if (recharge == nullptr) return;
    check(recharge->tome_ == tome.get(), "recharge borrows its tome");
    check(recharge->target == world.hero.get(), "recharge targets the hero");

    // Equipped, level 0, missing 2: gain = 1/(45-2) = 1/43.
    check(recharge->act(), "recharge act returns true");
    checkNear(tome->partialNow(), 1.0f / 43.0f, "one tick is 1/(45-missing)");
    checkNear(recharge->cooldown(), 1.0f, "the buff spent one TICK");

    // A tick short of full rolls over into exactly one charge.
    tome->setPartial(0.99f);
    recharge->act();
    checkEq(tome->chargeNow(), 2, "partial rolls over into a charge");

    // Full charge: partial is discarded.
    tome->setCharge(tome->chargeCapNow());
    tome->setPartial(0.5f);
    recharge->act();
    checkNear(tome->partialNow(), 0.0f, "full charge resets partial");

    // Cursed: the partial charge is discarded.
    tome->setCharge(1);
    tome->cursed = true;
    tome->setPartial(0.5f);
    recharge->act();
    checkNear(tome->partialNow(), 0.0f, "cursed recharge resets partial");
    tome->cursed = false;

    // MagicImmune: the partial charge is discarded.
    const spd::Ref<buffs_ns::Buff> immune = spd::makeRef<FakeMagicImmune>();
    world.hero->add(immune);
    tome->setPartial(0.5f);
    recharge->act();
    checkNear(tome->partialNow(), 0.0f, "Magic-Immune recharge resets partial");
    world.hero->remove(immune);

    // LockedFloor with no regeneration left: no gain, partial untouched.
    const spd::Ref<buffs_ns::LockedFloor> lock =
        spd::makeRef<buffs_ns::LockedFloor>();
    world.hero->add(lock);
    lock->removeTime(1000.0f);
    tome->setCharge(1);
    tome->setPartial(0.25f);
    recharge->act();
    checkNear(tome->partialNow(), 0.25f, "no regen -> no charge gain");
    checkEq(tome->chargeNow(), 1, "no regen -> charge unchanged");
    world.hero->remove(lock);

    // Level 8: missing = 9 + 5*(8-7)/3, so the tick is faster.
    const spd::Ref<TestHolyTome> tome8 = spd::makeRef<TestHolyTome>();
    for (int i = 0; i < 8; ++i) tome8->upgrade();
    world.hero->belongings.misc_ = tome8;
    tome8->setCharge(1);
    tome8->setPartial(0.0f);
    tome8->activate(world.hero.get());
    const spd::Ref<artifacts::HolyTome::TomeRecharge> recharge8 =
        std::static_pointer_cast<artifacts::HolyTome::TomeRecharge>(
            tome8->passiveNow());
    check(recharge8 != nullptr, "level 8 recharge attached");
    if (recharge8 != nullptr) {
        recharge8->act();
        float missing = static_cast<float>(tome8->chargeCapNow() - 1);
        missing += 5.0f * (8 - 7) / 3.0f;
        checkNear(tome8->partialNow(), 1.0f / (45.0f - missing),
                  "level>7 shortens the recharge");

        // The indicator colour with no quick spell is the else branch.
        checkEq(recharge8->indicatorColor(), 0x002157,
                "no quick spell -> default indicator colour");
    }
    tome8->setQuickSpell(nullptr);

    // onDetach drops the passive buff.
    tome8->onDetach();
    check(tome8->passiveNow() == nullptr, "onDetach clears the passive buff");

    world.hero->belongings.misc_ = nullptr;
}

// ---------------------------------------------------------------------------
// execute(CAST): the non-window branches
// ---------------------------------------------------------------------------
void testExecute() {
    World world;
    const spd::Ref<TestHolyTome> tome = spd::makeRef<TestHolyTome>();

    // Not equipped and no talent: nothing happens (GLog is skipped).
    tome->execute(world.hero.get(),
                  spd::String(artifacts::HolyTome::AC_CAST));
    check(tome->passiveNow() == nullptr, "unequipped CAST attaches nothing");
    checkEq(tome->chargeNow(), 3, "unequipped CAST spends nothing");

    // Cursed and equipped: nothing happens.
    world.hero->belongings.misc_ = tome;
    tome->cursed = true;
    tome->execute(world.hero.get(),
                  spd::String(artifacts::HolyTome::AC_CAST));
    check(tome->passiveNow() == nullptr, "cursed CAST attaches nothing");
    checkEq(tome->chargeNow(), 3, "cursed CAST spends nothing");
    tome->cursed = false;

    // Equipped and uncursed: the window branch is a headless no-op while no
    // GameScene exists.
    tome->execute(world.hero.get(),
                  spd::String(artifacts::HolyTome::AC_CAST));
    check(tome->passiveNow() == nullptr,
          "headless CAST window attaches nothing");
    checkEq(tome->chargeNow(), 3, "CAST window spends nothing");

    // canCast()'s ported short-circuit: no access -> false, spell untouched.
    world.hero->belongings.misc_ = nullptr;
    check(!tome->canCast(world.hero.get(), nullptr),
          "canCast false when not equipped and no talent");

    world.hero->belongings.misc_ = nullptr;
}

// ---------------------------------------------------------------------------
// Save format
// ---------------------------------------------------------------------------
void testBundle() {
    World world;

    const spd::Ref<TestHolyTome> tome = spd::makeRef<TestHolyTome>();
    tome->levelKnown = true;
    tome->cursedKnown = true;
    tome->upgrade();  // level 1, chargeCap 4
    tome->setCharge(3);
    tome->setPartial(0.5f);
    tome->setExp(7);

    spd::Bundle saved;
    tome->storeInBundle(saved);

    const std::vector<std::string> want = {
        "quantity", "level",   "levelKnown", "cursed",
        "cursedKnown", "kept_lost", "exp",   "charge",
        "partialcharge"};
    check(saved.getKeys() == want, "save keys and order");
    checkEq(saved.getInt("exp"), 7, "saved exp");
    checkEq(saved.getInt("charge"), 3, "saved charge");
    checkNear(saved.getFloat("partialcharge"), 0.5f, "saved partialcharge");

    saved.putString("__className", kName);
    spd::Bundle parent;
    parent.putBundle("it", saved);
    spd::Bundlable* const raw = parent.get("it");
    check(raw != nullptr, "Bundle.get restores through the registry");
    if (raw != nullptr) {
        const spd::Ref<artifacts::HolyTome> restored(
            static_cast<artifacts::HolyTome*>(raw));
        checkStr(spd::String(restored->javaClassName()), kName,
                 "restored class");
        checkEq(restored->level(), 1, "restored level");
        // Item::restore ran the virtual HolyTome::upgrade() first, so the cap
        // is 4 and the saved charge 3 is not clamped away.
        checkStr(restored->status(), "3/4",
                 "restored charge with the upgrade-rebuilt cap");
    }

    // A Java save's quick-spell class is ignored, not fatal.
    saved.putString("quick_cls",
                    "com.shatteredpixel.shatteredpixeldungeon.actors.hero."
                    "spells.GuidingLight");
    spd::Bundle parent2;
    parent2.putBundle("it", saved);
    spd::Bundlable* const raw2 = parent2.get("it");
    check(raw2 != nullptr, "restore with quick_cls succeeds");
    if (raw2 != nullptr) {
        const spd::Ref<artifacts::HolyTome> restored2(
            static_cast<artifacts::HolyTome*>(raw2));
        checkEq(restored2->level(), 1, "quick_cls restore keeps the level");
    }
}

}  // namespace

int main() {
    testIdentity();
    testConstructor();
    testActions();
    testCharge();
    testSpendCharge();
    testTomeRecharge();
    testExecute();
    testBundle();

    if (g_failures == 0) {
        std::printf("test_holy_tome: all %d checks passed\n", g_checks);
        return 0;
    }
    std::fprintf(stderr, "test_holy_tome: %d of %d checks FAILED\n",
                 g_failures, g_checks);
    return 1;
}
