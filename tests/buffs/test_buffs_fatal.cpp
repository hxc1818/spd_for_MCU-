// Fatal-path tests for the concrete buffs: every case MUST abort.
//
// WHY A SUBPROCESS
//   spd::throwJavaException() logs and aborts; there is no catching it. This
//   binary re-executes itself with the case name as argv[1]; the parent only
//   accepts "the child died" as a pass (see tests/buffs/test_buff_fatal.cpp for
//   the original plumbing).
//
// WHAT IS FATAL ON PURPOSE
//   * fx() on a buff whose target HAS a sprite: most buffs still refuse
//     because their sprite-state hook is unported (CharSprite's state queue
//     exists, but the per-state effect of each buff is not wired), so the port
//     refuses instead of silently dropping the visual state. SoulMark's
//     State.MARKED hook IS wired now and is covered by runParityChecks()
//     below instead of a fatal case.
//   * act() of LockedFloor/SwarmIntelTracker with Dungeon.level == null --
//     Java NPEs on the dereference, the port refuses loudly.
//   * Invisibility attaching to an Assassin hero: Preparation is unported.
//   * processDamage on a Paralysis whose resist check needs Dungeon.level.
//   * a mob with a pos outside the target's field of view in the swarm scan:
//     Java throws ArrayIndexOutOfBoundsException.

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>

#include "BuffTestFixture.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Barrier.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Chill.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Healing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invulnerability.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/LockedFloor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Paralysis.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Poison.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Sleep.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Slow.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/SoulMark.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/SwarmIntelTracker.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Crab.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <unistd.h>
#endif

namespace {

namespace actors = spd::game::com::shatteredpixel::shatteredpixeldungeon::
    actors;
namespace buffs = spd::game::com::shatteredpixel::shatteredpixeldungeon::
    actors::buffs;
namespace levels = spd::game::com::shatteredpixel::shatteredpixeldungeon::
    levels;

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Dungeon;

// A non-null sprite sentinel: the still-unported per-buff fx hooks only
// null-test it before refusing, so no CharSprite object is needed here.
actors::sprites::CharSprite* const kFakeSprite =
    reinterpret_cast<actors::sprites::CharSprite*>(1);

std::shared_ptr<levels::BuffTestLevel> makeLevel() {
    auto level = spd::makeRef<levels::BuffTestLevel>();
    level->setSize(5, 5);
    return level;
}

void caseParalysisFx() {
    auto ch = std::make_shared<actors::BuffTestChar>();
    auto b = std::make_shared<buffs::Paralysis>();
    b->attachTo(*ch);  // paralysed == 1
    ch->sprite = kFakeSprite;
    b->fx(true);
}

void caseInvisibilityFx() {
    auto ch = std::make_shared<actors::BuffTestChar>();
    auto b = std::make_shared<buffs::Invisibility>();
    b->attachTo(*ch);  // invisible == 1
    ch->sprite = kFakeSprite;
    b->fx(true);
}

void caseInvulnerabilityFx() {
    auto ch = std::make_shared<actors::BuffTestChar>();
    auto b = std::make_shared<buffs::Invulnerability>();
    b->attachTo(*ch);
    ch->sprite = kFakeSprite;
    b->fx(false);
}

void caseSleepFx() {
    auto ch = std::make_shared<actors::BuffTestChar>();
    auto b = std::make_shared<buffs::Sleep>();
    b->attachTo(*ch);
    ch->sprite = kFakeSprite;
    b->fx(true);
}

void caseLockedFloorNullLevel() {
    Dungeon::level = nullptr;
    auto ch = std::make_shared<actors::BuffTestChar>();
    auto b = std::make_shared<buffs::LockedFloor>();
    b->attachTo(*ch);
    b->act();
}

void caseSwarmNullLevel() {
    Dungeon::level = nullptr;
    auto ch = std::make_shared<actors::BuffTestChar>();
    auto b = std::make_shared<buffs::SwarmIntelTracker>();
    b->attachTo(*ch);
    b->act();
}

void caseSwarmMobPosOutOfBounds() {
    auto level = makeLevel();
    Dungeon::level = level;
    auto ch = std::make_shared<actors::BuffTestChar>();
    ch->fieldOfView.assign(25, 1);
    auto crab = spd::makeRef<actors::mobs::Crab>();
    crab->pos = 100;
    level->mobs.add(crab);
    auto b = std::make_shared<buffs::SwarmIntelTracker>();
    b->attachTo(*ch);
    b->act();
}

void caseInvisibilityAssassin() {
    auto hero = spd::makeRef<actors::hero::Hero>();
    hero->subClass = actors::hero::HeroSubClass::ASSASSIN;
    auto b = std::make_shared<buffs::Invisibility>();
    b->attachTo(*hero);
}

void caseParalysisProcessDamageNullLevel() {
    Dungeon::level = nullptr;
    auto ch = std::make_shared<actors::BuffTestChar>();
    ch->HP = 0;  // the resist branch is guaranteed
    auto b = std::make_shared<buffs::Paralysis>();
    b->attachTo(*ch);
    b->processDamage(5);
}

void caseChillDetachNeedsSharedChar() {
    // Chill::attachTo needs the Char's Ref for Buff::detach; an unmanaged
    // stack Char is outside the ownership contract.
    actors::BuffTestChar ch;
    auto b = std::make_shared<buffs::Chill>();
    b->attachTo(ch);
}

// The exact HoldFast name, so Barrier::act's guard sees it.
class HoldFastLikeBuff : public buffs::Buff {
public:
    const char* javaClassName() const override {
        return "com.shatteredpixel.shatteredpixeldungeon.actors.buffs.HoldFast";
    }
};

void caseBarrierHoldFast() {
    auto ch = std::make_shared<actors::BuffTestChar>();
    auto b = std::make_shared<buffs::Barrier>();
    b->attachTo(*ch);
    auto hf = std::make_shared<HoldFastLikeBuff>();
    hf->attachTo(*ch);
    b->act();
}

void caseHealingVial() {
    auto ch = std::make_shared<actors::BuffTestChar>();
    auto b = std::make_shared<buffs::Healing>();
    b->attachTo(*ch);
    b->setHeal(5, 0.0f, 1, true);
}

void casePoisonAttachSprite() {
    auto ch = std::make_shared<actors::BuffTestChar>();
    ch->sprite = kFakeSprite;
    auto b = std::make_shared<buffs::Poison>();
    b->attachTo(*ch);
}

void caseBarrierFx() {
    auto ch = std::make_shared<actors::BuffTestChar>();
    auto b = std::make_shared<buffs::Barrier>();
    b->attachTo(*ch);
    ch->sprite = kFakeSprite;
    b->fx(true);
}

struct Case {
    const char* name;
    void (*fn)();
};

const Case kCases[] = {
    {"paralysis-fx", caseParalysisFx},
    {"invisibility-fx", caseInvisibilityFx},
    {"invulnerability-fx", caseInvulnerabilityFx},
    {"sleep-fx", caseSleepFx},
    {"lockedfloor-null-level", caseLockedFloorNullLevel},
    {"swarm-null-level", caseSwarmNullLevel},
    {"swarm-mob-pos-oob", caseSwarmMobPosOutOfBounds},
    {"invisibility-assassin", caseInvisibilityAssassin},
    {"paralysis-processdamage-null-level",
     caseParalysisProcessDamageNullLevel},
    {"chill-unmanaged-char", caseChillDetachNeedsSharedChar},
    {"barrier-holdfast", caseBarrierHoldFast},
    {"healing-vial", caseHealingVial},
    {"poison-attach-sprite", casePoisonAttachSprite},
    {"barrier-fx", caseBarrierFx},
};

// -- parity checks for cases that used to be fatal ---------------------------
//
// SoulMark::fx is implemented: it drives CharSprite's State.MARKED queue.
// CharSprite's per-state particle effect for MARKED is itself a documented
// no-op, so this pins the queue traffic (the part Java's fx() is responsible
// for), not the unported VFX.
class RecordingCharSprite : public actors::sprites::CharSprite {
public:
    bool markedAdded = false;
    bool markedRemoved = false;

protected:
    void processStateAddition(State state) override {
        if (state == State::MARKED) markedAdded = true;
        CharSprite::processStateAddition(state);
    }
    void processStateRemoval(State state) override {
        if (state == State::MARKED) markedRemoved = true;
        CharSprite::processStateRemoval(state);
    }
};

int runParityChecks() {
    int failures = 0;
    auto ch = std::make_shared<actors::BuffTestChar>();
    const spd::Ref<RecordingCharSprite> sprite =
        spd::makeRef<RecordingCharSprite>();
    auto b = std::make_shared<buffs::SoulMark>();
    b->attachTo(*ch);
    // Attach first: Char::add refuses announced buffs when a sprite is already
    // attached (Char.cpp's documented showStatus seam), and SoulMark is
    // announced. The sprite only needs to exist for fx().
    ch->sprite = sprite.get();

    b->fx(true);
    sprite->update();
    if (!sprite->markedAdded) {
        std::fprintf(stderr, "FAIL: SoulMark::fx(true) adds State.MARKED\n");
        ++failures;
    }

    b->fx(false);
    sprite->update();
    if (!sprite->markedRemoved) {
        std::fprintf(stderr, "FAIL: SoulMark::fx(false) removes State.MARKED\n");
        ++failures;
    }
    return failures;
}

// -- re-exec plumbing --------------------------------------------------------

std::string selfExePath() {
#if defined(_WIN32)
    char buf[MAX_PATH];
    DWORD n = GetModuleFileNameA(nullptr, buf, MAX_PATH);
    if (n == 0 || n >= MAX_PATH) return std::string();
    return std::string(buf, n);
#else
    char buf[4096];
    ssize_t n = readlink("/proc/self/exe", buf, sizeof(buf) - 1);
    if (n <= 0) return std::string();
    buf[n] = '\0';
    return std::string(buf, static_cast<size_t>(n));
#endif
}

const int kSurvived = 42;
const int kBadCase = 43;

int runChild(const char* name) {
    for (const Case& c : kCases) {
        if (std::string(c.name) == name) {
            std::fprintf(stderr, "fatal-case %s: entering\n", name);
            c.fn();
            std::fprintf(stderr, "fatal-case %s: SURVIVED, expected abort\n",
                         name);
            return kSurvived;
        }
    }
    std::fprintf(stderr, "fatal-case: no such case '%s'\n", name);
    return kBadCase;
}

int runParent(const std::string& exe) {
    int failures = 0;
    for (const Case& c : kCases) {
        std::string cmd = "\"" + exe + "\" " + c.name;
        int rc = std::system(cmd.c_str());
        bool died = rc != 0 && rc != kSurvived && rc != kBadCase;
        std::printf("  %-36s -> child exit %d (%s)\n", c.name, rc,
                    died ? "aborted as expected" : "DID NOT ABORT");
        if (!died) ++failures;
    }
    return failures == 0 ? 0 : 1;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc > 1) return runChild(argv[1]);

    const int parityFailures = runParityChecks();

    std::string exe = selfExePath();
    if (exe.empty()) {
        std::fprintf(stderr, "FAIL: cannot locate this binary for re-exec\n");
        return 1;
    }
    const int fatalFailures = runParent(exe);
    return (parityFailures == 0 && fatalFailures == 0) ? 0 : 1;
}
