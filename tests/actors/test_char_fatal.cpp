// Fatal-path tests for the Char headless core.
//
// WHY A SUBPROCESS
//   spd::throwJavaException() logs and aborts the process; there is no
//   catching it. This binary re-executes itself as a child with the case name
//   as argv[1]; the parent only accepts "the child died" as a pass. A child
//   that survives returns the sentinel 42, so a missing fatal call is
//   distinguishable from an expected crash.
//
// WHAT IS FATAL ON PURPOSE (each one pins a refusal the port documents):
//   * add() on an unmanaged (stack) Char -- every Java flow there passed
//     `this` into Actor.chars().contains; the port needs a shared reference
//     and refuses to fabricate a dangling one (Char::selfRefAsActor);
//   * destroy() on an unmanaged Char -- same rule, same helper;
//   * die() with a DeathMarkTracker attached -- its detachOnDeath() needs
//     sprites, sounds and talents, none ported; half-applying it would
//     silently diverge, so the port refuses (Char::die);
//   * spendConstant() with timeFreeze attached -- processTime() is not
//     ported (Char::spendConstant);
//   * spendConstant() with Swiftthistle.TimeBubble attached -- same, its
//     processTime() is unported.
// Chill no longer aborts: Chill is ported and Char::spend applies
// Chill::speedFactor() exactly (Slow still suppresses it, test_char.cpp).

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <unistd.h>
#endif

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {

class FatalCharTestChar : public Char {
public:
    bool act() override { return false; }
    const char* javaClassName() const override {
        return "com.spdtest.FatalCharTestChar";
    }
    using Char::spend;
    using Char::spendConstant;
};

namespace buffs {

class FatalCharTestBuff : public Buff {
public:
    static constexpr const char* kName =
        "com.spdtest.buffs.FatalCharTestBuff";
    const char* javaClassName() const override { return kName; }
    bool isInstanceOf(const char* n) const override {
        return std::strcmp(n, kName) == 0 || Buff::isInstanceOf(n);
    }
};

// --- doubles for the unported classes the Char branches name, with the exact
// --- production class names the exact-class queries look up.
const char* const kDeathMarkTrackerName =
    "com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.rogue."
    "DeathMark.DeathMarkTracker";
const char* const kTimeFreezeName =
    "com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
    "TimekeepersHourglass.timeFreeze";
const char* const kTimeBubbleName =
    "com.shatteredpixel.shatteredpixeldungeon.plants.Swiftthistle.TimeBubble";

class DeathMarkTrackerLikeBuff : public Buff {
public:
    const char* javaClassName() const override {
        return kDeathMarkTrackerName;
    }
};

class TimeFreezeLikeBuff : public Buff {
public:
    const char* javaClassName() const override { return kTimeFreezeName; }
};

class TimeBubbleLikeBuff : public Buff {
public:
    const char* javaClassName() const override { return kTimeBubbleName; }
};

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd

namespace {

namespace actors = spd::game::com::shatteredpixel::shatteredpixeldungeon::
    actors;
namespace buffs = spd::game::com::shatteredpixel::shatteredpixeldungeon::
    actors::buffs;

// -- the cases: each one MUST abort ------------------------------------------

void caseAddUnmanaged() {
    actors::FatalCharTestChar ch;  // stack instance: no shared owner
    const auto b = std::make_shared<buffs::FatalCharTestBuff>();
    ch.add(b);
}

void caseDestroyUnmanaged() {
    actors::FatalCharTestChar ch;
    ch.destroy();
}

void caseDieDeathMark() {
    const auto ch = std::make_shared<actors::FatalCharTestChar>();
    const auto tracker = std::make_shared<buffs::DeathMarkTrackerLikeBuff>();
    tracker->attachTo(*ch);
    ch->die();
}

void caseSpendTimeFreeze() {
    const auto ch = std::make_shared<actors::FatalCharTestChar>();
    const auto freeze = std::make_shared<buffs::TimeFreezeLikeBuff>();
    freeze->attachTo(*ch);
    ch->spendConstant(1.0f);
}

void caseSpendTimeBubble() {
    const auto ch = std::make_shared<actors::FatalCharTestChar>();
    const auto bubble = std::make_shared<buffs::TimeBubbleLikeBuff>();
    bubble->attachTo(*ch);
    ch->spendConstant(1.0f);
}

struct Case {
    const char* name;
    void (*fn)();
};

const Case kCases[] = {
    {"add-unmanaged", caseAddUnmanaged},
    {"destroy-unmanaged", caseDestroyUnmanaged},
    {"die-deathmark", caseDieDeathMark},
    {"spend-timefreeze", caseSpendTimeFreeze},
    {"spend-timebubble", caseSpendTimeBubble},
};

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

const int kSurvived = 42;  // child walked into the case and lived: a BUG
const int kBadCase = 43;   // parent handed the child an unknown case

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
        std::printf("  %-24s -> child exit %d (%s)\n", c.name, rc,
                    died ? "aborted as expected" : "DID NOT ABORT");
        if (!died) ++failures;
    }
    return failures == 0 ? 0 : 1;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc > 1) return runChild(argv[1]);

    std::string exe = selfExePath();
    if (exe.empty()) {
        std::fprintf(stderr, "FAIL: cannot locate this binary for re-exec\n");
        return 1;
    }
    return runParent(exe);
}
