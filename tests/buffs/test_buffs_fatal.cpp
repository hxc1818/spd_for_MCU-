// Fatal-path tests for the concrete buffs: every case MUST abort.
//
// WHY A SUBPROCESS
//   spd::throwJavaException() logs and aborts; there is no catching it. This
//   binary re-executes itself with the case name as argv[1]; the parent only
//   accepts "the child died" as a pass (see tests/buffs/test_buff_fatal.cpp for
//   the original plumbing).
//
// WHAT IS FATAL ON PURPOSE
//   * act() of LockedFloor/SwarmIntelTracker with Dungeon.level == null --
//     Java NPEs on the dereference, the port refuses loudly.
//   * Invisibility attaching to an Assassin hero: Preparation is unported.
//   * processDamage on a Paralysis whose resist check needs Dungeon.level.
//   * a mob with a pos outside the target's field of view in the swarm scan:
//     Java throws ArrayIndexOutOfBoundsException.
//   * HoldFast (Barrier), VialOfBlood (Healing) and unmanaged Chars (Chill).
//
// Most buff fx() hooks and Poison::attachTo are wired now and covered by
// runParityChecks() below instead of fatal cases.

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
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/HoldFast.h"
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

std::shared_ptr<levels::BuffTestLevel> makeLevel() {
    auto level = spd::makeRef<levels::BuffTestLevel>();
    level->setSize(5, 5);
    return level;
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

struct Case {
    const char* name;
    void (*fn)();
};

const Case kCases[] = {
    {"lockedfloor-null-level", caseLockedFloorNullLevel},
    {"swarm-null-level", caseSwarmNullLevel},
    {"swarm-mob-pos-oob", caseSwarmMobPosOutOfBounds},
    {"paralysis-processdamage-null-level",
     caseParalysisProcessDamageNullLevel},
    {"chill-unmanaged-char", caseChillDetachNeedsSharedChar},
};

// -- parity checks for cases that used to be fatal ---------------------------
//
// SoulMark, Paralysis, Invisibility, Invulnerability, Sleep, Barrier and
// Poison::attachTo are all wired to CharSprite/CellEmitter now. Headless
// (no active GameScene), the emitter pool returns nullptr and CharSprite
// processes its state queue directly.
class RecordingCharSprite : public actors::sprites::CharSprite {
public:
    bool markedAdded = false;
    bool markedRemoved = false;
    bool invisAdded = false;
    bool invisRemoved = false;
    bool auraAdded = false;
    bool auraRemoved = false;
    bool shieldAdded = false;
    bool shieldRemoved = false;

    void showStatus(int, const spd::String&) override {}

protected:
    void processStateAddition(State state) override {
        if (state == State::MARKED) markedAdded = true;
        if (state == State::INVISIBLE) invisAdded = true;
        if (state == State::AURA) auraAdded = true;
        if (state == State::SHIELDED) shieldAdded = true;
        CharSprite::processStateAddition(state);
    }
    void processStateRemoval(State state) override {
        if (state == State::MARKED) markedRemoved = true;
        if (state == State::INVISIBLE) invisRemoved = true;
        if (state == State::AURA) auraRemoved = true;
        if (state == State::SHIELDED) shieldRemoved = true;
        CharSprite::processStateRemoval(state);
    }
};

int runParityChecks() {
    int failures = 0;

    // SoulMark
    {
        auto ch = std::make_shared<actors::BuffTestChar>();
        const spd::Ref<RecordingCharSprite> sprite =
            spd::makeRef<RecordingCharSprite>();
        auto b = std::make_shared<buffs::SoulMark>();
        b->attachTo(*ch);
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
    }

    // Paralysis
    {
        auto ch = std::make_shared<actors::BuffTestChar>();
        const spd::Ref<RecordingCharSprite> sprite =
            spd::makeRef<RecordingCharSprite>();
        auto b = std::make_shared<buffs::Paralysis>();
        b->attachTo(*ch);  // paralysed == 1
        ch->sprite = sprite.get();

        b->fx(true);
        if (!sprite->paused) {
            std::fprintf(stderr, "FAIL: Paralysis::fx(true) pauses sprite\n");
            ++failures;
        }
        b->fx(false);
        if (sprite->paused) {
            std::fprintf(stderr, "FAIL: Paralysis::fx(false) unpauses sprite\n");
            ++failures;
        }
    }

    // Invisibility
    {
        auto ch = std::make_shared<actors::BuffTestChar>();
        const spd::Ref<RecordingCharSprite> sprite =
            spd::makeRef<RecordingCharSprite>();
        auto b = std::make_shared<buffs::Invisibility>();
        b->attachTo(*ch);  // invisible == 1
        ch->sprite = sprite.get();

        b->fx(true);
        sprite->update();
        if (!sprite->invisAdded) {
            std::fprintf(stderr, "FAIL: Invisibility::fx(true) adds State.INVISIBLE\n");
            ++failures;
        }
        ch->invisible = 0;
        b->fx(false);
        sprite->update();
        if (!sprite->invisRemoved) {
            std::fprintf(stderr, "FAIL: Invisibility::fx(false) removes State.INVISIBLE\n");
            ++failures;
        }
    }

    // Invulnerability
    {
        auto ch = std::make_shared<actors::BuffTestChar>();
        const spd::Ref<RecordingCharSprite> sprite =
            spd::makeRef<RecordingCharSprite>();
        auto b = std::make_shared<buffs::Invulnerability>();
        b->attachTo(*ch);
        ch->sprite = sprite.get();

        b->fx(true);
        sprite->update();
        if (!sprite->auraAdded) {
            std::fprintf(stderr, "FAIL: Invulnerability::fx(true) adds State.AURA\n");
            ++failures;
        }
        b->fx(false);
        sprite->update();
        if (!sprite->auraRemoved) {
            std::fprintf(stderr, "FAIL: Invulnerability::fx(false) removes State.AURA\n");
            ++failures;
        }
    }

    // Sleep
    {
        auto ch = std::make_shared<actors::BuffTestChar>();
        const spd::Ref<RecordingCharSprite> sprite =
            spd::makeRef<RecordingCharSprite>();
        auto b = std::make_shared<buffs::Sleep>();
        b->attachTo(*ch);
        ch->sprite = sprite.get();
        b->fx(true);
    }

    // Barrier
    {
        auto ch = std::make_shared<actors::BuffTestChar>();
        const spd::Ref<RecordingCharSprite> sprite =
            spd::makeRef<RecordingCharSprite>();
        auto b = std::make_shared<buffs::Barrier>();
        b->attachTo(*ch);
        ch->sprite = sprite.get();

        b->fx(true);
        sprite->update();
        if (!sprite->shieldAdded) {
            std::fprintf(stderr, "FAIL: Barrier::fx(true) adds State.SHIELDED\n");
            ++failures;
        }
        b->fx(false);
        sprite->update();
        if (!sprite->shieldRemoved) {
            std::fprintf(stderr, "FAIL: Barrier::fx(false) removes State.SHIELDED\n");
            ++failures;
        }
    }

    // Poison::attachTo with a real sprite (headless CellEmitter returns null)
    {
        auto ch = std::make_shared<actors::BuffTestChar>();
        const spd::Ref<RecordingCharSprite> sprite =
            spd::makeRef<RecordingCharSprite>();
        ch->sprite = sprite.get();
        auto b = std::make_shared<buffs::Poison>();
        if (!b->attachTo(*ch)) {
            std::fprintf(stderr, "FAIL: Poison::attachTo returns true with sprite\n");
            ++failures;
        }
    }

    // Invisibility::attachTo(ASSASSIN) attaches Preparation
    {
        auto hero = spd::makeRef<actors::hero::Hero>();
        hero->subClass = actors::hero::HeroSubClass::ASSASSIN;
        auto b = std::make_shared<buffs::Invisibility>();
        b->attachTo(*hero);
        if (hero->buff("com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
                       "Preparation") == nullptr) {
            std::fprintf(stderr,
                         "FAIL: Invisibility::attachTo(ASSASSIN) attaches "
                         "Preparation\n");
            ++failures;
        }
    }

    // Barrier::act() with a real HoldFast buff
    {
        auto ch = std::make_shared<actors::BuffTestChar>();
        auto b = std::make_shared<buffs::Barrier>();
        b->attachTo(*ch);
        auto hf = spd::makeRef<buffs::HoldFast>();
        hf->attachTo(*ch);
        b->act();
    }

    // Healing::setHeal(..., applyVialEffect=true) with VialOfBlood
    {
        auto ch = std::make_shared<actors::BuffTestChar>();
        auto b = std::make_shared<buffs::Healing>();
        b->attachTo(*ch);
        b->setHeal(5, 0.0f, 1, true);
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
