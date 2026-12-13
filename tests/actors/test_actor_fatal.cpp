// Fatal-path test for Actor::init().
//
// WHY A SUBPROCESS
//   spd::throwJavaException() logs and aborts the process; there is no
//   catching it (an uncaught Java exception is a fatal bug in the port, not
//   a recoverable condition). A test that the abort HAPPENS cannot run
//   in-process: this binary re-executes itself as a child with the case name
//   as argv[1], the child walks into the fatal call, and the parent only
//   accepts "the child died" as a pass. A child that walks into the case and
//   somehow survives returns the sentinel 42, so "the fatal call is missing"
//   is distinguishable from "the child crashed as expected".
//
// WHAT IS FATAL ON PURPOSE
//   Actor::init() is a loud stub (Actor.h): it would seed the scheduler from
//   Dungeon.hero, Dungeon.level.mobs (with Mob.restoreEnemy()) and
//   Dungeon.level.blobs, none of which are ported. Java's first line would
//   have NPE'd without a hero, so "refuse loudly" is the faithful failure
//   mode -- a silent no-op would look like a seeded scheduler.

#include <cstdio>
#include <cstdlib>
#include <string>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"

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

// -- the cases: each one MUST abort ------------------------------------------

void caseInit() {
    actors::Actor::init();  // fatal stub: names Dungeon/Level/Mob, aborts
}

struct Case {
    const char* name;
    void (*fn)();
};

const Case kCases[] = {
    {"init-fatal-stub", caseInit},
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
            // Reaching this means the "fatal" call was not fatal.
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
        // Quote the exe path: the build dir may contain spaces.
        std::string cmd = "\"" + exe + "\" " + c.name;
        int rc = std::system(cmd.c_str());
        bool died = rc != 0 && rc != kSurvived && rc != kBadCase;
        std::printf("  %-20s -> child exit %d (%s)\n", c.name, rc,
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
