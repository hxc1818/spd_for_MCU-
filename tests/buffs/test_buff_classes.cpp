// Per-class pins for the first batch of concrete buffs.
//
// WHAT THIS PINS
//   1. The Java constants and defaults: every DURATION (and the mutable
//      statics), Fury.LEVEL, Sleep.SWS, Foresight.DISTANCE, each buff's
//      buffType/announced instance initializer, and the inherited
//      BUFF_PRIO.
//   2. icon() ids, checked against the BuffIndicator.java numbers (a shifted
//      id would break the UI mapping without any compile error).
//   3. iconFadePercent() at a known cooldown -- the exact float bits, not a
//      rounded decimal -- for every override.
    //   4. The per-class math that is more than a fade: Chill.speedFactor(),
//      Recharging.remainder(), the empower counters, AdrenalineSurge's
//      interval bookkeeping.
//   5. iconTextDisplay() and two full desc() strings against the baked
//      English tables (Chill's two-argument format and WandEmpower's %d/%d).
//
// The fatal/sprite paths live in test_buffs_fatal.cpp; attach/detach and the
// bundle format live in test_buff_behaviour.cpp.

#include <cfloat>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Adrenaline.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/AdrenalineSurge.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Bless.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Chill.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Cripple.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Daze.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Doom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Foresight.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Fury.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Haste.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Hex.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invulnerability.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/LockedFloor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Paralysis.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/PhysicalEmpower.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Recharging.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Roots.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Sleep.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Slow.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/SoulMark.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Speed.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Stamina.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/SwarmIntelTracker.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Terror.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Vertigo.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Vulnerable.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/WandEmpower.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Weakness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"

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

void checkStr(const spd::String& got, const char* want, const char* what) {
    ++g_checks;
    if (std::strcmp(got.c_str(), want) != 0) {
        std::fprintf(stderr, "FAIL: %s (got \"%s\", want \"%s\")\n", what,
                     got.c_str(), want);
        ++g_failures;
    }
}

}  // namespace

namespace {

namespace actors = spd::game::com::shatteredpixel::shatteredpixeldungeon::
    actors;
namespace buffs = spd::game::com::shatteredpixel::shatteredpixeldungeon::
    actors::buffs;
namespace ui = spd::game::com::shatteredpixel::shatteredpixeldungeon::ui;

using actors::Actor;
using buffs::Buff;

// The common FlavourBuff shape: a fresh instance at now == 0.
struct FlavourRow {
    const char* label;
    spd::Ref<buffs::FlavourBuff> buff;
    float duration;
    Buff::buffType type;
    bool announced;
    int32_t icon;
    float fade;  // iconFadePercent at cooldown 0 (expected literal)
};

void testFlavourDefaults() {
    Actor::clear();
    const FlavourRow rows[] = {
        {"Slow", std::make_shared<buffs::Slow>(), buffs::Slow::DURATION,
         Buff::buffType::NEGATIVE, true, ui::BuffIndicator::TIME, 0.9f},
        {"Speed", std::make_shared<buffs::Speed>(), buffs::Speed::DURATION,
         Buff::buffType::NEUTRAL, false, ui::BuffIndicator::NONE, 0.0f},
        {"Haste", std::make_shared<buffs::Haste>(), buffs::Haste::DURATION,
         Buff::buffType::POSITIVE, false, ui::BuffIndicator::HASTE, 0.95f},
        {"Chill", std::make_shared<buffs::Chill>(), buffs::Chill::DURATION,
         Buff::buffType::NEGATIVE, true, ui::BuffIndicator::FROST, 0.9f},
        {"Recharging", std::make_shared<buffs::Recharging>(),
         buffs::Recharging::DURATION, Buff::buffType::POSITIVE, false,
         ui::BuffIndicator::RECHARGING, 29.0f / 30.0f},
        {"Adrenaline", std::make_shared<buffs::Adrenaline>(),
         buffs::Adrenaline::DURATION, Buff::buffType::POSITIVE, true,
         ui::BuffIndicator::UPGRADE, 0.9f},
        {"Cripple", std::make_shared<buffs::Cripple>(),
         buffs::Cripple::DURATION, Buff::buffType::NEGATIVE, true,
         ui::BuffIndicator::CRIPPLE, 0.9f},
        {"Bless", std::make_shared<buffs::Bless>(), buffs::Bless::DURATION,
         Buff::buffType::POSITIVE, true, ui::BuffIndicator::BLESS,
         29.0f / 30.0f},
        {"Daze", std::make_shared<buffs::Daze>(), buffs::Daze::DURATION,
         Buff::buffType::NEGATIVE, true, ui::BuffIndicator::DAZE, 0.8f},
        {"Hex", std::make_shared<buffs::Hex>(), buffs::Hex::DURATION,
         Buff::buffType::NEGATIVE, true, ui::BuffIndicator::HEX,
         29.0f / 30.0f},
        {"Vulnerable", std::make_shared<buffs::Vulnerable>(),
         buffs::Vulnerable::DURATION, Buff::buffType::NEGATIVE, true,
         ui::BuffIndicator::VULNERABLE, 0.95f},
        {"Weakness", std::make_shared<buffs::Weakness>(),
         buffs::Weakness::DURATION, Buff::buffType::NEGATIVE, true,
         ui::BuffIndicator::WEAKNESS, 0.95f},
        {"Vertigo", std::make_shared<buffs::Vertigo>(),
         buffs::Vertigo::DURATION, Buff::buffType::NEGATIVE, true,
         ui::BuffIndicator::VERTIGO, 0.9f},
        {"Stamina", std::make_shared<buffs::Stamina>(),
         buffs::Stamina::DURATION, Buff::buffType::POSITIVE, false,
         ui::BuffIndicator::HASTE, 0.99f},
        {"Roots", std::make_shared<buffs::Roots>(), buffs::Roots::DURATION,
         Buff::buffType::NEGATIVE, true, ui::BuffIndicator::ROOTS, 0.8f},
        {"Terror", std::make_shared<buffs::Terror>(),
         buffs::Terror::DURATION, Buff::buffType::NEGATIVE, true,
         ui::BuffIndicator::TERROR, 0.95f},
        {"Sleep", std::make_shared<buffs::Sleep>(), 0.0f,
         Buff::buffType::NEUTRAL, false, ui::BuffIndicator::NONE, 0.0f},
        {"SoulMark", std::make_shared<buffs::SoulMark>(),
         buffs::SoulMark::DURATION, Buff::buffType::NEGATIVE, true,
         ui::BuffIndicator::INVERT_MARK, 0.9f},
        {"Invulnerability", std::make_shared<buffs::Invulnerability>(),
         buffs::Invulnerability::DURATION, Buff::buffType::POSITIVE, true,
         ui::BuffIndicator::ANKH, 2.0f / 3.0f},
        {"Paralysis", std::make_shared<buffs::Paralysis>(),
         buffs::Paralysis::DURATION, Buff::buffType::NEGATIVE, true,
         ui::BuffIndicator::PARALYSIS, 0.9f},
        {"Invisibility", std::make_shared<buffs::Invisibility>(),
         buffs::Invisibility::DURATION, Buff::buffType::POSITIVE, true,
         ui::BuffIndicator::INVISIBLE, 0.95f},
        {"Foresight", std::make_shared<buffs::Foresight>(),
         buffs::Foresight::DURATION, Buff::buffType::POSITIVE, false,
         ui::BuffIndicator::FORESIGHT, 0.9975f},
    };

    for (const FlavourRow& r : rows) {
        check(r.buff->actPriority() == Actor::BUFF_PRIO,
              (std::string(r.label) + ": BUFF_PRIO").c_str());
        checkBits(r.buff->cooldown(), 0.0f,
                  (std::string(r.label) + ": fresh cooldown 0").c_str());
        check(r.buff->type == r.type,
              (std::string(r.label) + ": buffType").c_str());
        check(r.buff->announced == r.announced,
              (std::string(r.label) + ": announced").c_str());
        check(r.buff->icon() == r.icon,
              (std::string(r.label) + ": icon id").c_str());
        checkBits(r.buff->iconFadePercent(), r.fade,
                  (std::string(r.label) + ": fade at cooldown 0").c_str());
        check(r.buff->isInstanceOf("com.shatteredpixel.shatteredpixeldungeon."
                                  "actors.buffs.FlavourBuff"),
              (std::string(r.label) + ": is a FlavourBuff").c_str());
        check(r.buff->isInstanceOf(
                  "com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Buff"),
              (std::string(r.label) + ": is a Buff").c_str());
    }

    checkBits(buffs::Slow::DURATION, 10.0f, "Slow.DURATION");
    checkBits(buffs::Speed::DURATION, 10.0f, "Speed.DURATION");
    checkBits(buffs::Haste::DURATION, 20.0f, "Haste.DURATION");
    checkBits(buffs::Chill::DURATION, 10.0f, "Chill.DURATION");
    checkBits(buffs::Recharging::DURATION, 30.0f, "Recharging.DURATION");
    checkBits(buffs::Adrenaline::DURATION, 10.0f, "Adrenaline.DURATION");
    checkBits(buffs::Cripple::DURATION, 10.0f, "Cripple.DURATION");
    checkBits(buffs::Bless::DURATION, 30.0f, "Bless.DURATION");
    checkBits(buffs::Daze::DURATION, 5.0f, "Daze.DURATION");
    checkBits(buffs::Hex::DURATION, 30.0f, "Hex.DURATION");
    checkBits(buffs::Vulnerable::DURATION, 20.0f, "Vulnerable.DURATION");
    checkBits(buffs::Weakness::DURATION, 20.0f, "Weakness.DURATION");
    checkBits(buffs::Vertigo::DURATION, 10.0f, "Vertigo.DURATION");
    checkBits(buffs::Stamina::DURATION, 100.0f, "Stamina.DURATION");
    checkBits(buffs::Roots::DURATION, 5.0f, "Roots.DURATION");
    checkBits(buffs::Terror::DURATION, 20.0f, "Terror.DURATION");
    checkBits(buffs::Sleep::SWS, 1.5f, "Sleep.SWS");
    checkBits(buffs::SoulMark::DURATION, 10.0f, "SoulMark.DURATION");
    checkBits(buffs::Invulnerability::DURATION, 3.0f,
              "Invulnerability.DURATION");
    checkBits(buffs::Paralysis::DURATION, 10.0f, "Paralysis.DURATION");
    checkBits(buffs::Invisibility::DURATION, 20.0f, "Invisibility.DURATION");
    checkBits(buffs::Foresight::DURATION, 400.0f, "Foresight.DURATION");
    check(buffs::Foresight::DISTANCE == 8, "Foresight.DISTANCE");
    checkBits(buffs::Fury::LEVEL, 0.5f, "Fury.LEVEL");
    checkBits(buffs::AdrenalineSurge::DURATION, 200.0f,
              "AdrenalineSurge.DURATION is 200");
}

// The Buff (not FlavourBuff) subclasses.
void testBuffDefaults() {
    Actor::clear();
    {
        const auto b = std::make_shared<buffs::Fury>();
        check(b->type == Buff::buffType::POSITIVE, "Fury POSITIVE");
        check(b->announced, "Fury announced");
        check(b->icon() == ui::BuffIndicator::FURY, "Fury icon FURY");
        checkBits(b->iconFadePercent(), 0.0f, "Fury keeps the base fade");
    }
    {
        const auto b = std::make_shared<buffs::Doom>();
        check(b->type == Buff::buffType::NEGATIVE, "Doom NEGATIVE");
        check(b->announced, "Doom announced");
        check(b->icon() == ui::BuffIndicator::CORRUPT, "Doom icon CORRUPT");
    }
    {
        const auto b = std::make_shared<buffs::WandEmpower>();
        check(b->type == Buff::buffType::POSITIVE, "WandEmpower POSITIVE");
        check(!b->announced, "WandEmpower not announced");
        check(b->icon() == ui::BuffIndicator::WAND, "WandEmpower icon WAND");
        check(b->dmgBoost == 0 && b->left == 0, "WandEmpower fields default 0");
        checkBits(b->iconFadePercent(), 1.0f, "WandEmpower fade at left 0");
        checkStr(b->iconTextDisplay(), "0", "WandEmpower text at left 0");
    }
    {
        const auto b = std::make_shared<buffs::AdrenalineSurge>();
        check(b->type == Buff::buffType::POSITIVE, "AdrenalineSurge POSITIVE");
        check(b->icon() == ui::BuffIndicator::UPGRADE,
              "AdrenalineSurge icon UPGRADE");
        checkBits(b->iconFadePercent(), 0.995f,
                  "AdrenalineSurge fade fresh");
        check(b->boost() == 0, "AdrenalineSurge boost defaults 0");
    }
    {
        const auto b = std::make_shared<buffs::PhysicalEmpower>();
        check(b->type == Buff::buffType::POSITIVE, "PhysicalEmpower POSITIVE");
        check(b->icon() == ui::BuffIndicator::UPGRADE,
              "PhysicalEmpower icon UPGRADE");
        // No hero: the headless reduction reads 0 talent points.
        checkBits(b->iconFadePercent(), 1.0f,
                  "PhysicalEmpower fade with no hero");
        checkStr(b->iconTextDisplay(), "0", "PhysicalEmpower text");
    }
    {
        const auto b = std::make_shared<buffs::LockedFloor>();
        check(b->type == Buff::buffType::NEUTRAL, "LockedFloor NEUTRAL");
        check(b->icon() == ui::BuffIndicator::LOCKED_FLOOR,
              "LockedFloor icon");
        check(b->regenOn(), "LockedFloor starts with time left");
        b->addTime(10.0f);   // capped at 50
        b->removeTime(60.0f);
        check(!b->regenOn(), "LockedFloor can go below zero");
    }
    {
        const auto b = std::make_shared<buffs::SwarmIntelTracker>();
        check(b->icon() == ui::BuffIndicator::NONE,
              "SwarmIntelTracker fresh icon NONE");
        checkBits(b->iconFadePercent(), 1.0f, "SwarmIntelTracker fresh fade");
        checkStr(b->iconTextDisplay(), "0", "SwarmIntelTracker fresh text");
    }
    {
        const auto b = std::make_shared<buffs::Paralysis::ParalysisResist>();
        check(b->type == Buff::buffType::POSITIVE,
              "ParalysisResist POSITIVE");
        check(b->icon() == ui::BuffIndicator::NONE,
              "ParalysisResist icon NONE");
        check(b->actPriority() == Actor::BUFF_PRIO,
              "ParalysisResist without target keeps its field priority");
        check(b->immunities().isEmpty(),
              "ParalysisResist is not immune before a resist");
    }
}

// Chill's speed factor: 10% per remaining turn, floored at 50%.
void testChillSpeedFactor() {
    Actor::clear();
    const auto b = std::make_shared<buffs::Chill>();
    checkBits(b->speedFactor(), 1.0f, "Chill speedFactor fresh");
    Actor::delayChar(b, 3.0f);
    checkBits(b->speedFactor(), 0.7f, "Chill speedFactor at 3 turns");
    Actor::delayChar(b, 2.0f);
    checkBits(b->speedFactor(), 0.5f, "Chill speedFactor at 5 turns");
    Actor::delayChar(b, 5.0f);
    checkBits(b->speedFactor(), 0.5f, "Chill speedFactor floored at 50%");

    // desc: %1$s is the .## turns, %2$s the reduction percent.
    Actor::clear();
    const auto d = std::make_shared<buffs::Chill>();
    checkStr(d->desc(),
             "Not quite frozen, but still much too cold.\n\nChilled "
             "targets perform all actions more slowly, depending on how many "
             "turns are left in the effect. At its worst, this is equivalent "
             "to being slowed.\n\nTurns of chill remaining: 1.\nSpeed is "
             "reduced by: 0%",
             "Chill desc formats both arguments");
    Actor::delayChar(d, 2.0f);
    checkStr(d->desc(),
             "Not quite frozen, but still much too cold.\n\nChilled "
             "targets perform all actions more slowly, depending on how many "
             "turns are left in the effect. At its worst, this is equivalent "
             "to being slowed.\n\nTurns of chill remaining: 3.\nSpeed is "
             "reduced by: 20%",
             "Chill desc after 2 turns (visual 3, 20%)");
}

// Recharging's partial-turn remainder, clamped to [.., 1].
void testRechargingRemainder() {
    Actor::clear();
    const auto b = std::make_shared<buffs::Recharging>();
    checkBits(b->remainder(), 0.0f, "Recharging remainder fresh");
    Actor::delayChar(b, 0.5f);
    checkBits(b->remainder(), 0.5f, "Recharging remainder 0.5");
    Actor::delayChar(b, 1.0f);
    checkBits(b->remainder(), 1.0f, "Recharging remainder clamps at 1");
}

// The empower counters: set() keeps the better offer.
void testEmpowerCounters() {
    {
        const auto b = std::make_shared<buffs::WandEmpower>();
        b->set(4, 3);
        check(b->dmgBoost == 4 && b->left == 3, "WandEmpower set(4, 3)");
        b->set(2, 1);
        check(b->dmgBoost == 2 && b->left == 3,
              "WandEmpower keeps the larger zap count");
        b->set(5, 5);
        check(b->left == 5, "WandEmpower takes a larger zap count");
        checkStr(b->iconTextDisplay(), "5", "WandEmpower text");
        checkStr(b->desc(),
                 "Your damage-dealing wands have been empowered, increasing "
                 "the amount of damage they deal for a few hits.\n\nBonus "
                 "damage: 5.\nHits remaining: 5.",
                 "WandEmpower desc substitutes both ints");
    }
    {
        const auto b = std::make_shared<buffs::PhysicalEmpower>();
        b->set(2, 3);  // 6 > 0
        check(b->dmgBoost == 2 && b->left == 3, "PhysicalEmpower set(2, 3)");
        b->set(1, 5);  // 5 is not > 6
        check(b->dmgBoost == 2 && b->left == 3,
              "PhysicalEmpower rejects a weaker product");
        b->set(3, 3);  // 9 > 6
        check(b->dmgBoost == 3 && b->left == 3,
              "PhysicalEmpower accepts a stronger product");
    }
}

// AdrenalineSurge: reset aligns the interval, act consumes one boost.
void testAdrenalineSurgeTiming() {
    Actor::clear();
    const auto b = std::make_shared<buffs::AdrenalineSurge>();
    b->reset(3, 2.5f);
    check(b->boost() == 3, "reset sets boost");
    checkBits(b->cooldown(), 2.5f, "reset spends interval - cooldown");
    checkStr(b->iconTextDisplay(), "3",
             "iconText is (int)(cooldown + 1) after reset");

    b->delay(1.5f);
    checkBits(b->cooldown(), 4.0f, "delay spends");

    check(b->act(), "AdrenalineSurge act returns true");
    check(b->boost() == 2, "act consumes one boost");
    checkBits(b->cooldown(), 6.5f, "act spends the interval");
}

// Names come from the baked English tables through each class's chain.
void testNames() {
    checkStr(std::make_shared<buffs::Slow>()->name(), "slowed", "Slow name");
    checkStr(std::make_shared<buffs::Chill>()->name(), "chilled",
             "Chill name");
    checkStr(std::make_shared<buffs::Haste>()->name(), "haste", "Haste name");
    checkStr(std::make_shared<buffs::Terror>()->name(), "terrified",
             "Terror name");
    checkStr(std::make_shared<buffs::Invulnerability>()->name(),
             "invulnerable", "Invulnerability name");
    checkStr(std::make_shared<buffs::Paralysis>()->name(), "paralysed",
             "Paralysis name");
    checkStr(std::make_shared<buffs::Fury>()->name(), "furious", "Fury name");
    checkStr(std::make_shared<buffs::Doom>()->name(), "doomed", "Doom name");
    checkStr(std::make_shared<buffs::PhysicalEmpower>()->name(),
             "physically empowered", "PhysicalEmpower name");
}

}  // namespace

int main() {
    testFlavourDefaults();
    testBuffDefaults();
    testChillSpeedFactor();
    testRechargingRemainder();
    testEmpowerCounters();
    testAdrenalineSurgeTiming();
    testNames();

    if (g_failures != 0) {
        std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
        return 1;
    }
    std::printf("all %d buff-class checks passed\n", g_checks);
    return 0;
}
