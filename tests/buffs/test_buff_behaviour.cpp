// Behavioural pins for the first batch of concrete buffs.
//
// WHAT THIS PINS
//   1. attach/detach side effects: Roots' rooted flag (and the flying
//      refusal), Chill detaching Burning, Invulnerability detaching
//      Paralysis/Frost and exposing both as immunities, Invisibility's and
//      Paralysis's invisible/paralysed counters, Paralysis's damage-resist
//      breakout, Terror's recover() bookkeeping.
//   2. act(): FlavourBuff expiry for a concrete subclass, Fury's
//      HP-threshold detach, LockedFloor's unlock detach, the SWARM
//      tracker's alert-range/grace cycle.
//   3. The exact bundle keys and the registry round-trip through
//      Char -> Bundle text -> Char, including the Java getInt-on-float quirk
//      in SwarmIntelTracker.
//
// Fatal paths (sprite calls, refusals) are in test_buffs_fatal.cpp.

#include <cstdio>
#include <cstring>
#include <memory>
#include <string>

#include "BuffTestFixture.h"
#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/AdrenalineSurge.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Chill.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Fury.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invulnerability.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/LockedFloor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/LostInventory.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Paralysis.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/PhysicalEmpower.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Roots.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Slow.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/SwarmIntelTracker.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Terror.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/WandEmpower.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Crab.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/watabou/utils/Random.h"

namespace {

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const char* what) {
    ++g_checks;
    if (!ok) {
        std::fprintf(stderr, "FAIL: %s\n", what);
        ++g_failures;
    }
}

int32_t bits(float f) {
    int32_t b;
    std::memcpy(&b, &f, sizeof(b));
    return b;
}

void checkBits(float got, float want, const char* what) {
    ++g_checks;
    if (bits(got) != bits(want)) {
        std::fprintf(stderr, "FAIL: %s (got %#010x, want %#010x)\n", what,
                     static_cast<unsigned>(bits(got)),
                     static_cast<unsigned>(bits(want)));
        ++g_failures;
    }
}

}  // namespace

namespace {

namespace actors = spd::game::com::shatteredpixel::shatteredpixeldungeon::
    actors;
namespace buffs = spd::game::com::shatteredpixel::shatteredpixeldungeon::
    actors::buffs;
namespace levels = spd::game::com::shatteredpixel::shatteredpixeldungeon::
    levels;

using actors::Actor;
using actors::BuffTestChar;
using buffs::Buff;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::Dungeon;

void testRoots() {
    Actor::clear();
    const auto ch = std::make_shared<BuffTestChar>();
    const auto roots = std::make_shared<buffs::Roots>();
    check(roots->attachTo(*ch), "Roots attaches to a grounded char");
    check(ch->rooted, "Roots sets Char.rooted");
    roots->detach();
    check(!ch->rooted, "Roots detach clears Char.rooted");

    const auto flyer = std::make_shared<BuffTestChar>();
    flyer->flying = true;
    const auto roots2 = std::make_shared<buffs::Roots>();
    check(!roots2->attachTo(*flyer), "Roots refuses a flying char");
    check(flyer->buff("com.shatteredpixel.shatteredpixeldungeon.actors."
                      "buffs.Roots") == nullptr,
          "the refused Roots is not attached");
}

void testChillDetachesBurning() {
    Actor::clear();
    const auto ch = std::make_shared<BuffTestChar>();
    const auto burning = std::make_shared<buffs::BurningLikeBuff>();
    check(burning->attachTo(*ch), "Burning double attaches");
    const auto chill = std::make_shared<buffs::Chill>();
    check(chill->attachTo(*ch), "Chill attaches");
    check(ch->buff(buffs::kBurningName) == nullptr,
          "Chill detaches Burning before attaching");
    check(ch->buff("com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
                   "Chill") == chill,
          "Chill itself is attached");
}

void testInvulnerability() {
    Actor::clear();
    const auto ch = std::make_shared<BuffTestChar>();
    const auto para = std::make_shared<buffs::ParalysisLikeBuff>();
    const auto frost = std::make_shared<buffs::FrostLikeBuff>();
    check(para->attachTo(*ch) && frost->attachTo(*ch),
          "Paralysis/Frost doubles attach");
    const auto inv = std::make_shared<buffs::Invulnerability>();
    check(inv->attachTo(*ch), "Invulnerability attaches");
    check(ch->buff(buffs::kParalysisName) == nullptr,
          "Invulnerability detaches Paralysis");
    check(ch->buff(buffs::kFrostName) == nullptr,
          "Invulnerability detaches Frost");
    check(ch->isImmune(*std::make_shared<buffs::ParalysisLikeBuff>()),
          "Invulnerability grants Paralysis immunity");
    check(ch->isImmune(*std::make_shared<buffs::FrostLikeBuff>()),
          "Invulnerability grants Frost immunity");
}

void testInvisibilityCounts() {
    Actor::clear();
    const auto ch = std::make_shared<BuffTestChar>();
    const auto i1 = std::make_shared<buffs::Invisibility>();
    const auto i2 = std::make_shared<buffs::Invisibility>();
    check(i1->attachTo(*ch) && i2->attachTo(*ch), "two invisibilities attach");
    check(ch->invisible == 2, "each attach increments Char.invisible");
    i1->detach();
    check(ch->invisible == 1, "detach decrements once");
    buffs::Invisibility::dispel(*ch);
    check(ch->invisible == 0, "dispel detaches the remaining instance");
    check(ch->buff("com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
                   "Invisibility") == nullptr,
          "no Invisibility is left");
}

void testParalysis() {
    Actor::clear();
    spd::game::com::watabou::utils::Random::pushGenerator(1234);
    const auto level = spd::makeRef<levels::BuffTestLevel>();
    level->setSize(5, 5);
    Dungeon::level = level;

    const auto ch = std::make_shared<BuffTestChar>();
    ch->pos = 12;
    ch->HP = 0;  // guarantees the resist draw (NormalIntRange(0, hp) == 0)
    const auto para = std::make_shared<buffs::Paralysis>();
    check(para->attachTo(*ch), "Paralysis attaches");
    check(ch->paralysed == 1, "attach increments Char.paralysed");

    para->processDamage(5);
    check(ch->buff("com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
                   "Paralysis$ParalysisResist") != nullptr,
          "processDamage appends the resist buff");
    check(ch->buff("com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
                   "Paralysis") == nullptr,
          "a resisted paralysis detaches");
    check(ch->paralysed == 0, "detach decrements Char.paralysed");
    check(ch->isImmune(*para),
          "the resist buff grants one turn of Paralysis immunity");

    Dungeon::level = nullptr;
    spd::game::com::watabou::utils::Random::popGenerator();
}

void testTerrorRecover() {
    Actor::clear();
    const auto ch = std::make_shared<BuffTestChar>();
    const auto t = std::make_shared<buffs::Terror>();
    check(t->attachTo(*ch), "Terror attaches");
    Actor::delayChar(t, 10.0f);
    checkBits(t->cooldown(), 10.0f, "Terror at 10 turns");
    t->recover();
    checkBits(t->cooldown(), 5.0f, "recover spends 5 turns");
    t->ignoreNextHit = true;
    t->recover();
    checkBits(t->cooldown(), 5.0f, "ignoreNextHit swallows one recover");
    check(!t->ignoreNextHit, "and clears the flag");
    t->recover();
    check(ch->buff("com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
                   "Terror") == nullptr,
          "recover detaches at zero");
}

void testFuryAct() {
    Actor::clear();
    const auto ch = std::make_shared<BuffTestChar>();
    ch->HT = 100;
    ch->HP = 40;
    const auto f = std::make_shared<buffs::Fury>();
    check(f->attachTo(*ch), "Fury attaches");
    check(f->act(), "Fury act returns true");
    check(ch->buff("com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
                   "Fury") != nullptr,
          "Fury stays below the HP threshold");
    ch->HP = 60;
    f->act();
    check(ch->buff("com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
                   "Fury") == nullptr,
          "Fury detaches above 50% HP");
}

void testLockedFloor() {
    Actor::clear();
    const auto level = spd::makeRef<levels::BuffTestLevel>();
    level->setSize(5, 5);
    level->locked = true;
    Dungeon::level = level;

    const auto ch = std::make_shared<BuffTestChar>();
    const auto lf = std::make_shared<buffs::LockedFloor>();
    check(lf->attachTo(*ch), "LockedFloor attaches");
    lf->act();
    spd::Bundle saved;
    lf->storeInBundle(saved);
    checkBits(saved.getFloat("left"), 49.0f, "act decays left by one");
    check(ch->buff("com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
                   "LockedFloor") != nullptr,
          "LockedFloor stays on a locked floor");

    level->locked = false;
    lf->act();
    check(ch->buff("com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
                   "LockedFloor") == nullptr,
          "LockedFloor detaches once the floor unlocks");
    Dungeon::level = nullptr;
}

void testSwarmTracker() {
    Actor::clear();

    const auto level = spd::makeRef<levels::BuffTestLevel>();
    level->setSize(5, 5);
    Dungeon::level = level;

    const auto ch = std::make_shared<BuffTestChar>();
    ch->pos = 0;
    ch->fieldOfView.assign(25, 0);
    ch->fieldOfView[0] = 1;

    const auto crab = spd::makeRef<actors::mobs::Crab>();
    crab->pos = 0;
    level->mobs.add(crab);

    // A restored alert state: the display fields (icon/fade/text/desc) are
    // driven directly, because swarmAlertRange() grows from Mob's private
    // timeSeenAt, which only Mob::act() writes.
    const auto tracker = std::make_shared<buffs::SwarmIntelTracker>();
    check(tracker->attachTo(*ch), "SwarmIntelTracker attaches");
    spd::Bundle restored;
    restored.putInt("alert_range", 12);
    restored.putFloat("left", 5.0f);
    tracker->restoreFromBundle(restored);
    check(tracker->icon() ==
              spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::
                  BuffIndicator::TARGETED,
          "alert range 12 shows TARGETED");
    checkBits(tracker->iconFadePercent(), 0.0f, "alert range 12 fades fully");
    check(tracker->iconTextDisplay().equals("12"), "alert range 12 as text");

    // act() rescans the level: a visible mob with no accumulated sight has
    // range 0, so the alert drops and the 5-turn grace starts counting from
    // the target's cooldown (which is 0 here).
    tracker->act();
    check(tracker->icon() ==
              spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::
                  BuffIndicator::TARGETED,
          "the grace keeps TARGETED after sight is lost");

    // The Java getInt-on-float quirk: leftAtZero is a float, saved as one and
    // restored with getInt(). 0.5 truncates to 0, which flips the icon.
    ch->timeToNow();
    Actor::delayChar(ch, 4.5f);
    tracker->act();  // leftAtZero = 5 - 4.5 = 0.5
    check(tracker->icon() ==
              spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::
                  BuffIndicator::TARGETED,
          "a fractional 0.5 grace is still TARGETED");
    spd::Bundle saved;
    tracker->storeInBundle(saved);
    checkBits(saved.getFloat("left"), 0.5f, "leftAtZero saves as a float");
    spd::Bundle reread;
    std::string text;
    saved.write(text, false);
    spd::Bundle::read(text, reread);
    const auto tracker2 = std::make_shared<buffs::SwarmIntelTracker>();
    tracker2->restoreFromBundle(reread);
    check(tracker2->icon() ==
              spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::
                  BuffIndicator::NONE,
          "restoring 0.5 with getInt() truncates to 0 (Java quirk)");

    Dungeon::level = nullptr;
}

void testBundleKeys() {
    {
        const auto t = std::make_shared<buffs::Terror>();
        t->object = 42;
        spd::Bundle b;
        t->storeInBundle(b);
        check(b.contains("time") && b.contains("id"), "Terror keeps Actor keys");
        check(b.getInt("object") == 42, "Terror saves object");
        const auto t2 = std::make_shared<buffs::Terror>();
        t2->restoreFromBundle(b);
        check(t2->object == 42 && t2->buffObject() == 42,
              "Terror restores object and exposes it through buffObject");
    }
    {
        const auto w = std::make_shared<buffs::WandEmpower>();
        w->set(4, 3);
        spd::Bundle b;
        w->storeInBundle(b);
        check(b.getInt("boost") == 4 && b.getInt("left") == 3,
              "WandEmpower keys boost/left");
        const auto w2 = std::make_shared<buffs::WandEmpower>();
        w2->restoreFromBundle(b);
        check(w2->dmgBoost == 4 && w2->left == 3, "WandEmpower round-trips");
    }
    {
        const auto p = std::make_shared<buffs::PhysicalEmpower>();
        p->set(3, 2);
        spd::Bundle b;
        p->storeInBundle(b);
        check(b.getInt("boost") == 3 && b.getInt("left") == 2,
              "PhysicalEmpower keys boost/left");
    }
    {
        const auto a = std::make_shared<buffs::AdrenalineSurge>();
        a->reset(2, 1.5f);
        spd::Bundle b;
        a->storeInBundle(b);
        check(b.getInt("boost") == 2, "AdrenalineSurge saves boost");
        checkBits(b.getFloat("interval"), 1.5f,
                  "AdrenalineSurge saves interval as a float");
        const auto a2 = std::make_shared<buffs::AdrenalineSurge>();
        a2->restoreFromBundle(b);
        check(a2->boost() == 2, "AdrenalineSurge restores boost");
    }
    {
        const auto s = std::make_shared<buffs::Slow>();
        spd::Bundle b;
        s->storeInBundle(b);
        const std::vector<std::string> keys = b.getKeys();
        check(keys.size() == 2 && b.contains("time") && b.contains("id"),
              "a fieldless buff stores exactly Actor's time and id");
    }
}

void testRegistryRoundTrip() {
    Actor::clear();
    const auto ch = std::make_shared<BuffTestChar>();
    ch->pos = 7;
    ch->HP = 11;
    ch->HT = 20;
    const auto slow = std::make_shared<buffs::Slow>();
    check(slow->attachTo(*ch), "Slow attaches");
    Actor::delayChar(slow, 2.5f);
    const auto terror = std::make_shared<buffs::Terror>();
    terror->object = 9;
    check(terror->attachTo(*ch), "Terror attaches");

    spd::Bundle saved;
    ch->storeInBundle(saved);
    std::string text;
    check(saved.write(text, false), "bundle writes");
    spd::Bundle reread;
    check(spd::Bundle::read(text, reread), "bundle reads");

    const auto ch2 = std::make_shared<BuffTestChar>();
    ch2->restoreFromBundle(reread);
    const spd::Ref<Buff> slow2 = ch2->buff(
        "com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Slow");
    check(slow2 != nullptr, "Slow restored by registry name");
    checkBits(slow2->cooldown(), 2.5f, "Slow time restored bit-exactly");
    const spd::Ref<Buff> terror2 = ch2->buff(
        "com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Terror");
    check(terror2 != nullptr, "Terror restored by registry name");
    check(terror2->buffObject() == 9, "Terror object restored");
}

void testLostInventory() {
    Actor::clear();
    const auto hero = spd::makeRef<actors::hero::Hero>();
    check(!hero->belongings.lostInventory(),
          "the hero starts with an inventory");
    const auto lost = std::make_shared<buffs::LostInventory>();
    check(lost->attachTo(*hero), "LostInventory attaches to the hero");
    check(hero->belongings.lostInventory(),
          "attach hides the hero's belongings");
    lost->detach();
    check(!hero->belongings.lostInventory(),
          "detach restores the hero's belongings");

    const auto ch = std::make_shared<BuffTestChar>();
    const auto lost2 = std::make_shared<buffs::LostInventory>();
    check(lost2->attachTo(*ch), "LostInventory attaches to a non-hero");
    check(lost2->icon() ==
              spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::
                  BuffIndicator::NOINV,
          "LostInventory icon NOINV");
    lost2->detach();
}

void testFlavourExpiry() {
    Actor::clear();
    const auto ch = std::make_shared<BuffTestChar>();
    const auto s = std::make_shared<buffs::Slow>();
    check(s->attachTo(*ch), "Slow attaches for expiry");
    check(s->act(), "FlavourBuff act returns true");
    check(ch->buff("com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
                   "Slow") == nullptr,
          "Slow expires through FlavourBuff::act");
}

}  // namespace

int main() {
    testRoots();
    testChillDetachesBurning();
    testInvulnerability();
    testInvisibilityCounts();
    testParalysis();
    testTerrorRecover();
    testFuryAct();
    testLockedFloor();
    testSwarmTracker();
    testBundleKeys();
    testRegistryRoundTrip();
    testLostInventory();
    testFlavourExpiry();

    if (g_failures != 0) {
        std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
        return 1;
    }
    std::printf("all %d buff-behaviour checks passed\n", g_checks);
    return 0;
}
