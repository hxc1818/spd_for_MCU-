// Unit tests for items.artifacts.CloakOfShadows and its minimal base
// items.artifacts.Artifact
// (src/game/.../items/artifacts/{Artifact,CloakOfShadows}.{h,cpp}).
//
// WHAT THIS PINS:
//  1. Identity: the JVM binary names, registry resolution/newInstance, the
//     isInstanceOf chains CloakOfShadows -> Artifact -> KindofMisc ->
//     EquipableItem -> Item and cloakStealth -> ArtifactBuff -> Buff, and the
//     Messages chains (including the Artifact base text and the nested buff's
//     own name/desc).
//  2. The Java instance initializer: exp 0, levelCap 10, charge = chargeCap =
//     min(level+3, 10) = 3, STEALTH default action, unique, not a bones item;
//     upgrade() raises the charge cap (capped at 10) and the level.
//  3. actions(): DROP/THROW/EQUIP, UNEQUIP once equipped, STEALTH only when
//     charged (or active), uncursed and equipped.
//  4. charge()/directCharge(): the Light Cloak off-hand factor, the equipped
//     factor, curses, and the cap clamp.
//  5. execute(STEALTH): the real toggle -- attach increments Char.invisible,
//     a second execute detaches it, zero charge and curses do nothing.
//  6. cloakStealth: one charge per four turns, the exp formula, level-up
//     bookkeeping, exhaustion detach, dispel, icon/fade/text/desc.
//  7. cloakRecharge: charge gain, the full-charge reset, cursed reset,
//     cooldown tick and the TICK spend.
//  8. The Bundle round trip: Artifact's keys (exp/charge/partialcharge) after
//     Item's, the active buff under "buff", and registry restore -- where
//     Item's restore runs the virtual upgrade() before charge is clamped.
//
// doUnequip()/collect() reach EquipableItem/Item loud stubs and are not called.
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
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/Artifact.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/CloakOfShadows.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace artifacts = spdn::items::artifacts;
namespace hero_ns = spdn::actors::hero;
namespace buffs_ns = spdn::actors::buffs;
namespace messages = spdn::messages;

const char* const kName =
    "com.shatteredpixel.shatteredpixeldungeon.items.artifacts.CloakOfShadows";
const char* const kArtifact =
    "com.shatteredpixel.shatteredpixeldungeon.items.artifacts.Artifact";
const char* const kArtifactBuff =
    "com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
    "Artifact$ArtifactBuff";
const char* const kStealth =
    "com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
    "CloakOfShadows$cloakStealth";
const char* const kRecharge =
    "com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
    "CloakOfShadows$cloakRecharge";
const char* const kKindofMisc =
    "com.shatteredpixel.shatteredpixeldungeon.items.KindofMisc";
const char* const kEquipable =
    "com.shatteredpixel.shatteredpixeldungeon.items.EquipableItem";
const char* const kItem =
    "com.shatteredpixel.shatteredpixeldungeon.items.Item";
const char* const kBuff =
    "com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Buff";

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

// The protected Artifact state, exposed for assertions only.
class TestCloak : public artifacts::CloakOfShadows {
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
    void setCooldown(int value) { cooldown = value; }
    spd::Ref<artifacts::Artifact::ArtifactBuff> activeNow() const {
        return activeBuff_;
    }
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

// ---------------------------------------------------------------------------
// Identity, registry, Messages
// ---------------------------------------------------------------------------
void testIdentity() {
    artifacts::CloakOfShadows cloak;
    checkStr(spd::String(cloak.javaClassName()), kName, "javaClassName");

    check(cloak.isInstanceOf(kName), "isInstanceOf CloakOfShadows");
    check(cloak.isInstanceOf(kArtifact), "isInstanceOf Artifact");
    check(cloak.isInstanceOf(kKindofMisc), "isInstanceOf KindofMisc");
    check(cloak.isInstanceOf(kEquipable), "isInstanceOf EquipableItem");
    check(cloak.isInstanceOf(kItem), "isInstanceOf Item");
    check(!cloak.isInstanceOf(kBuff), "not a Buff");

    const messages::MessageClass* c = cloak.messageClass();
    check(c != nullptr, "messageClass non-null");
    if (c != nullptr) {
        check(std::string(c->name) == kName, "chain: CloakOfShadows");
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

    // The nested buff chain is separate: cloakStealth -> ArtifactBuff -> Buff.
    const spd::Ref<artifacts::CloakOfShadows::cloakStealth> stealth =
        spd::makeRef<artifacts::CloakOfShadows::cloakStealth>();
    checkStr(spd::String(stealth->javaClassName()), kStealth,
             "cloakStealth javaClassName");
    check(stealth->isInstanceOf(kStealth), "stealth isInstanceOf itself");
    check(stealth->isInstanceOf(kArtifactBuff),
          "stealth isInstanceOf ArtifactBuff");
    check(stealth->isInstanceOf(kBuff), "stealth isInstanceOf Buff");

    const messages::MessageClass* bc = stealth->messageClass();
    check(bc != nullptr, "stealth messageClass non-null");
    if (bc != nullptr) {
        check(std::string(bc->name) == kStealth, "buff chain: cloakStealth");
        bc = bc->superclass;
    }
    if (bc != nullptr) {
        check(std::string(bc->name) == kArtifactBuff,
              "buff chain: ArtifactBuff");
        bc = bc->superclass;
    }
    if (bc != nullptr) {
        check(std::string(bc->name) == kBuff, "buff chain: Buff");
    }

    // Real text through the chains.
    checkStr(messages::Messages::get(cloak.messageClass(), "name"),
             "cloak of shadows", "Messages: CloakOfShadows.name");
    checkStr(messages::Messages::get(cloak.messageClass(), "ac_stealth"),
             "STEALTH", "Messages: CloakOfShadows.ac_stealth");
    checkStr(
        messages::Messages::get(artifacts::Artifact::staticMessageClass(),
                                "need_to_equip"),
        "You need to equip your artifact to do that.",
        "Messages: Artifact.need_to_equip");
    checkStr(messages::Messages::get(stealth->messageClass(), "name"),
             "cloaked", "Messages: cloakStealth.name");

    // Registry: both hand-registered classes resolve and construct.
    check(spd::findClass(kName) != nullptr, "registry resolves CloakOfShadows");
    spd::Bundlable* const raw = spd::newInstance(kName);
    check(raw != nullptr, "newInstance(CloakOfShadows)");
    if (raw != nullptr) {
        const spd::Ref<artifacts::CloakOfShadows> made(
            static_cast<artifacts::CloakOfShadows*>(raw));
        checkStr(spd::String(made->javaClassName()), kName,
                 "newInstance class");
    }
    check(spd::findClass(kArtifact) != nullptr, "registry resolves Artifact");
    spd::Bundlable* const rawA = spd::newInstance(kArtifact);
    check(rawA != nullptr, "newInstance(Artifact)");
    if (rawA != nullptr) {
        const spd::Ref<artifacts::Artifact> made(
            static_cast<artifacts::Artifact*>(rawA));
        checkStr(spd::String(made->javaClassName()), kArtifact,
                 "newInstance Artifact class");
    }
}

// ---------------------------------------------------------------------------
// Constructor fields and upgrade
// ---------------------------------------------------------------------------
void testConstructor() {
    TestCloak cloak;

    checkEq(cloak.level(), 0, "starts at level 0");
    checkEq(cloak.chargeNow(), 3, "charge = min(level+3, 10)");
    checkEq(cloak.chargeCapNow(), 3, "chargeCap = min(level+3, 10)");
    checkNear(cloak.partialNow(), 0.0f, "partialCharge 0");
    checkEq(cloak.expNow(), 0, "exp 0");
    checkEq(cloak.levelCapNow(), 10, "levelCap 10");
    check(cloak.unique, "unique");
    check(!cloak.bones, "bones = false (overrides EquipableItem's true)");
    checkStr(cloak.defaultAction(), "STEALTH", "default action STEALTH");
    check(!cloak.isUpgradable(), "artifacts are not upgradable by scrolls");
    checkEq(cloak.value(), 0, "value 0");

    checkEq(cloak.visiblyUpgraded(), 0, "unknown level shows 0");
    cloak.levelKnown = true;
    checkEq(cloak.visiblyUpgraded(), 0, "level 0 shows 0");
    checkEq(cloak.buffedLvl(), 0, "buffedLvl = level");
    checkEq(cloak.buffedVisiblyUpgraded(), 0, "buffedVisiblyUpgraded");

    cloak.upgrade();
    checkEq(cloak.level(), 1, "upgrade raises the level");
    checkEq(cloak.chargeCapNow(), 4, "upgrade raises the charge cap");
    checkEq(cloak.visiblyUpgraded(), 1, "level 1 on the 0..10 scale");
    checkEq(cloak.buffedVisiblyUpgraded(), 1, "buffed scale follows");

    for (int i = 0; i < 12; ++i) cloak.upgrade();
    checkEq(cloak.chargeCapNow(), 10, "chargeCap stops at 10");
}

// ---------------------------------------------------------------------------
// actions()
// ---------------------------------------------------------------------------
void testActions() {
    World world;
    const spd::Ref<TestCloak> cloak = spd::makeRef<TestCloak>();

    spd::ArrayList<spd::String> actions = cloak->actions(world.hero.get());
    checkEq(actions.size(), 3, "unequipped: DROP, THROW, EQUIP");
    if (actions.size() == 3) {
        checkStr(actions.get(0), "DROP", "action 0");
        checkStr(actions.get(1), "THROW", "action 1");
        checkStr(actions.get(2), "EQUIP", "action 2");
    }
    check(!hasAction(actions, "STEALTH"), "no STEALTH while unequipped");

    world.hero->belongings.misc_ = cloak;
    actions = cloak->actions(world.hero.get());
    checkEq(actions.size(), 4, "equipped and charged: +UNEQUIP +STEALTH");
    check(hasAction(actions, "UNEQUIP"), "equipped action is UNEQUIP");
    check(hasAction(actions, "STEALTH"), "charged STEALTH offered");

    cloak->setCharge(0);
    actions = cloak->actions(world.hero.get());
    check(!hasAction(actions, "STEALTH"), "no STEALTH without charge");

    cloak->setCharge(3);
    cloak->cursed = true;
    actions = cloak->actions(world.hero.get());
    check(!hasAction(actions, "STEALTH"), "no STEALTH while cursed");
    cloak->cursed = false;
}

// ---------------------------------------------------------------------------
// charge() / directCharge()
// ---------------------------------------------------------------------------
void testCharge() {
    World world;
    const spd::Ref<TestCloak> cloak = spd::makeRef<TestCloak>();
    cloak->upgrade();  // level 1, chargeCap 4
    cloak->setCharge(0);

    // No Light Cloak points: the off-hand factor is 0.
    cloak->charge(world.hero.get(), 16.0f);
    checkEq(cloak->chargeNow(), 0, "no talent points -> no charge");
    checkNear(cloak->partialNow(), 0.0f, "no partial charge");

    hero_ns::talent::initClassTalents(*world.hero);
    world.hero->upgradeTalent(hero_ns::Talent::LIGHT_CLOAK);  // 1 point

    // 0.25 * 16 * (0.75 * 1/3) = exactly 1 charge.
    cloak->charge(world.hero.get(), 16.0f);
    checkEq(cloak->chargeNow(), 1, "off-hand Light Cloak charges");
    checkNear(cloak->partialNow(), 0.0f, "partial rolled over");

    // Equipped: no off-hand penalty. 0.25 * 4 = 1.
    world.hero->belongings.misc_ = cloak;
    cloak->charge(world.hero.get(), 4.0f);
    checkEq(cloak->chargeNow(), 2, "equipped charge has no penalty");

    // Cursed: nothing at all.
    cloak->cursed = true;
    cloak->charge(world.hero.get(), 100.0f);
    checkEq(cloak->chargeNow(), 2, "cursed cloak gains nothing");
    cloak->cursed = false;

    // directCharge clamps to the cap.
    cloak->setCharge(0);
    cloak->directCharge(2);
    checkEq(cloak->chargeNow(), 2, "directCharge adds");
    cloak->directCharge(100);
    checkEq(cloak->chargeNow(), 4, "directCharge clamps to chargeCap");
    cloak->levelKnown = true;
    cloak->cursedKnown = true;
    checkStr(cloak->status(), "4/4", "status shows charge/chargeCap");
}

// ---------------------------------------------------------------------------
// execute(STEALTH): the toggle
// ---------------------------------------------------------------------------
void testActivation() {
    World world;
    const spd::Ref<TestCloak> cloak = spd::makeRef<TestCloak>();
    world.hero->belongings.misc_ = cloak;

    cloak->execute(world.hero.get(),
                   spd::String(artifacts::CloakOfShadows::AC_STEALTH));
    checkEq(world.hero->invisible, 1, "stealth counts one invisibility");
    check(cloak->activeNow() != nullptr, "active buff attached");
    if (cloak->activeNow() != nullptr) {
        check(cloak->activeNow()->target == world.hero.get(),
              "active buff targets the hero");
    }
    checkEq(cloak->chargeNow(), 3, "activating spends no charge");

    // While active, STEALTH stays offered even at zero charge.
    cloak->setCharge(0);
    spd::ArrayList<spd::String> actions = cloak->actions(world.hero.get());
    check(hasAction(actions, "STEALTH"), "active STEALTH offered at 0 charge");

    cloak->execute(world.hero.get(),
                   spd::String(artifacts::CloakOfShadows::AC_STEALTH));
    checkEq(world.hero->invisible, 0, "second execute releases invisibility");
    check(cloak->activeNow() == nullptr, "active buff detached");

    // Zero charge: nothing happens.
    cloak->execute(world.hero.get(),
                   spd::String(artifacts::CloakOfShadows::AC_STEALTH));
    checkEq(world.hero->invisible, 0, "no stealth without charge");
    check(cloak->activeNow() == nullptr, "no buff without charge");

    // Cursed: nothing happens.
    cloak->setCharge(3);
    cloak->cursed = true;
    cloak->execute(world.hero.get(),
                   spd::String(artifacts::CloakOfShadows::AC_STEALTH));
    checkEq(world.hero->invisible, 0, "no stealth while cursed");
    check(cloak->activeNow() == nullptr, "no buff while cursed");
    cloak->cursed = false;

    cloak->setCurrent(nullptr);  // drop the static curUser borrow
}

// ---------------------------------------------------------------------------
// cloakStealth
// ---------------------------------------------------------------------------
void testStealthBuff() {
    World world;
    const spd::Ref<TestCloak> cloak = spd::makeRef<TestCloak>();
    world.hero->belongings.misc_ = cloak;
    world.hero->lvl = 1;

    cloak->execute(world.hero.get(),
                   spd::String(artifacts::CloakOfShadows::AC_STEALTH));
    const spd::Ref<artifacts::CloakOfShadows::cloakStealth> stealth =
        std::static_pointer_cast<artifacts::CloakOfShadows::cloakStealth>(
            cloak->activeNow());
    check(stealth != nullptr, "active buff is a cloakStealth");
    if (stealth == nullptr) return;

    checkEq(stealth->icon(), spdn::ui::BuffIndicator::INVISIBLE,
            "stealth uses the INVISIBLE icon");

    // One charge per four turns; equal-level hero gives 10 exp.
    stealth->turnsToCost = 1;
    const int32_t chargeBefore = cloak->chargeNow();
    check(stealth->act(), "act returns true");
    checkEq(cloak->chargeNow(), chargeBefore - 1, "one charge spent");
    checkEq(cloak->expNow(), 10, "exp = round(10 * 1.1^0)");
    checkEq(stealth->turnsToCost, 4, "next charge cost in 4 turns");

    // Intermediate turns only count down.
    stealth->act();
    checkEq(cloak->chargeNow(), chargeBefore - 1, "no charge on turn 2");
    checkEq(cloak->expNow(), 10, "no exp on turn 2");
    checkEq(stealth->turnsToCost, 3, "turn counter 3");

    // The display hooks.
    stealth->turnsToCost = 2;
    checkNear(stealth->iconFadePercent(), 0.5f, "fade = (4-2)/4");
    checkStr(stealth->iconTextDisplay(), "2", "icon text is turnsToCost");
    check(stealth->desc().contains("Turns until charge use: 2"),
          "stealth desc carries turnsToCost");

    // Exhaustion: charge floors at 0, the buff detaches, invisibility ends.
    cloak->setCharge(0);
    stealth->turnsToCost = 1;
    stealth->act();
    checkEq(cloak->chargeNow(), 0, "charge floors at 0");
    check(cloak->activeNow() == nullptr, "exhausted buff detached");
    checkEq(world.hero->invisible, 0, "detach releases invisibility");
    checkEq(stealth->turnsToCost, 0, "exhaustion leaves turnsToCost 0");

    // dispel(): consumes a charge only when turnsToCost is already 0.
    cloak->setCharge(3);
    cloak->execute(world.hero.get(),
                   spd::String(artifacts::CloakOfShadows::AC_STEALTH));
    const spd::Ref<artifacts::CloakOfShadows::cloakStealth> stealth2 =
        std::static_pointer_cast<artifacts::CloakOfShadows::cloakStealth>(
            cloak->activeNow());
    check(stealth2 != nullptr, "second stealth attached");
    if (stealth2 != nullptr) {
        stealth2->turnsToCost = 0;
        stealth2->dispel();
        checkEq(cloak->chargeNow(), 2, "dispel consumes a charge");
        check(cloak->activeNow() == nullptr, "dispel detaches");
        checkEq(world.hero->invisible, 0, "dispel releases invisibility");
    }

    cloak->setCurrent(nullptr);
}

// ---------------------------------------------------------------------------
// cloakRecharge
// ---------------------------------------------------------------------------
void testRechargeBuff() {
    World world;
    const spd::Ref<TestCloak> cloak = spd::makeRef<TestCloak>();
    world.hero->belongings.misc_ = cloak;
    cloak->activate(world.hero.get());

    const spd::Ref<artifacts::CloakOfShadows::cloakRecharge> recharge =
        std::static_pointer_cast<artifacts::CloakOfShadows::cloakRecharge>(
            cloak->passiveNow());
    check(recharge != nullptr, "activate installs cloakRecharge");
    if (recharge == nullptr) return;
    checkStr(spd::String(recharge->javaClassName()), kRecharge,
             "cloakRecharge class name");
    check(recharge->target == world.hero.get(),
          "recharge targets the hero");

    // Full charge: partial is discarded, the artifact cooldown ticks.
    cloak->setCharge(cloak->chargeCapNow());
    cloak->setPartial(0.5f);
    cloak->setCooldown(2);
    check(recharge->act(), "recharge act returns true");
    checkNear(cloak->partialNow(), 0.0f, "full charge resets partial");
    checkEq(cloak->cooldownNow(), 1, "artifact cooldown ticks down");
    checkNear(recharge->cooldown(), 1.0f, "the buff spent one TICK");

    // Charging: one tick adds 1/(45-missing).
    cloak->setCharge(1);
    cloak->setPartial(0.0f);
    recharge->act();
    const float tick = cloak->partialNow();
    check(tick > 0.0f && tick < 1.0f, "a recharge tick is a partial charge");

    // A tick short of full rolls over into exactly one charge.
    cloak->setPartial(0.999f);
    recharge->act();
    checkEq(cloak->chargeNow(), 2, "partial rolls over into a charge");
    check(cloak->partialNow() < 1.0f, "remainder stays below 1");

    // Cursed: the partial charge is discarded.
    cloak->cursed = true;
    cloak->setPartial(0.5f);
    recharge->act();
    checkNear(cloak->partialNow(), 0.0f, "cursed recharge resets partial");
    cloak->cursed = false;
}

// ---------------------------------------------------------------------------
// Save format
// ---------------------------------------------------------------------------
void testBundle() {
    World world;

    const spd::Ref<TestCloak> cloak = spd::makeRef<TestCloak>();
    cloak->levelKnown = true;
    cloak->cursedKnown = true;
    cloak->upgrade();  // level 1, chargeCap 4
    cloak->setCharge(3);
    cloak->setPartial(0.5f);
    cloak->setExp(7);

    spd::Bundle saved;
    cloak->storeInBundle(saved);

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
        const spd::Ref<artifacts::CloakOfShadows> restored(
            static_cast<artifacts::CloakOfShadows*>(raw));
        checkStr(spd::String(restored->javaClassName()), kName,
                 "restored class");
        checkEq(restored->level(), 1, "restored level");
        // Item::restore ran the virtual CloakOfShadows::upgrade() first, so
        // the cap is 4 and the saved charge 3 is not clamped away.
        checkStr(restored->status(), "3/4",
                 "restored charge with the upgrade-rebuilt cap");
    }

    // The active buff travels under "buff" and is rebuilt by hand on restore.
    const spd::Ref<TestCloak> cloak2 = spd::makeRef<TestCloak>();
    world.hero->belongings.misc_ = cloak2;
    cloak2->execute(world.hero.get(),
                    spd::String(artifacts::CloakOfShadows::AC_STEALTH));
    const spd::Ref<artifacts::CloakOfShadows::cloakStealth> stealth =
        std::static_pointer_cast<artifacts::CloakOfShadows::cloakStealth>(
            cloak2->activeNow());
    check(stealth != nullptr, "cloak2 stealth attached");
    if (stealth != nullptr) stealth->turnsToCost = 2;

    spd::Bundle saved2;
    cloak2->storeInBundle(saved2);
    check(saved2.contains("buff"), "active buff saved under buff");
    checkEq(saved2.getBundle("buff").getInt("turnsToCost"), 2,
            "nested buff saves turnsToCost");

    saved2.putString("__className", kName);
    spd::Bundle parent2;
    parent2.putBundle("it", saved2);
    spd::Bundlable* const raw2 = parent2.get("it");
    check(raw2 != nullptr, "second restore succeeds");
    if (raw2 != nullptr) {
        const spd::Ref<artifacts::CloakOfShadows> restored2(
            static_cast<artifacts::CloakOfShadows*>(raw2));

        // A fresh hero: activate() re-attaches the restored stealth buff.
        const spd::Ref<hero_ns::Hero> hero2 = spd::makeRef<hero_ns::Hero>();
        spdn::Dungeon::hero = hero2;
        restored2->activate(hero2.get());
        checkEq(hero2->invisible, 1,
                "restored stealth re-attaches on activate");
        int stealthCount = 0;
        for (const spd::Ref<buffs_ns::Buff>& b : hero2->buffs(kStealth)) {
            (void)b;
            ++stealthCount;
        }
        checkEq(stealthCount, 1, "one restored stealth buff");
    }

    cloak2->setCurrent(nullptr);
}

}  // namespace

int main() {
    testIdentity();
    testConstructor();
    testActions();
    testCharge();
    testActivation();
    testStealthBuff();
    testRechargeBuff();
    testBundle();

    if (g_failures == 0) {
        std::printf("test_cloak_of_shadows: all %d checks passed\n", g_checks);
        return 0;
    }
    std::fprintf(stderr, "test_cloak_of_shadows: %d of %d checks FAILED\n",
                 g_failures, g_checks);
    return 1;
}
