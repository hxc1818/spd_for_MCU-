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
//   * destroy() on an unmanaged Char -- same rule, same helper.
// die()/spendConstant() no longer abort: DeathMarkTracker::detachOnDeath and
// timeFreeze/TimeBubble::processTime are ported and wired (test_hero_wiring
// covers the live TimeBubble routing).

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

struct Case {
    const char* name;
    void (*fn)();
};

const Case kCases[] = {
    {"add-unmanaged", caseAddUnmanaged},
    {"destroy-unmanaged", caseDestroyUnmanaged},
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
