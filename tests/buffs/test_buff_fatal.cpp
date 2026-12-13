// Fatal-path tests for the Buff family and the Messages helpers they use.
//
// WHY A SUBPROCESS
//   spd::throwJavaException() logs and aborts the process; there is no
//   catching it. A test that the abort HAPPENS cannot run in-process: this
//   binary re-executes itself as a child with the case name as argv[1], the
//   child walks into the fatal call, and the parent only accepts "the child
//   died" as a pass. A child that survives returns the sentinel 42, so
//   "the fatal call is missing" is distinguishable from "the child crashed
//   as expected".
//
// WHAT IS FATAL ON PURPOSE (each one pins a refusal the port documents):
//   * detach on a buff with a null target -- Java NPE'd on the unconditional
//     target.remove(), Buff.java:85;
//   * attachTo on an unmanaged (stack) buff -- Java's GC always had a
//     reference for `this`; the port's shared ownership must be able to
//     produce one (Buff::selfRef);
//   * append/affect with a null target -- Java NPE'd at target.isImmune,
//     Buff.java:69;
//   * a factory name the registry does not know -- Java's
//     Reflection.newInstance reported and returned null, then NPE'd;
//   * a DecimalFormat pattern the port refuses (grouping) -- only the
//     subset the game's own patterns use is ported, and a silently wrong
//     format would reach buff descriptions;
//   * an unknown conversion in a message format -- the format engine throws
//     (fatal) rather than return a half-formatted template that could reach
//     a save or a test oracle.

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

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

class FatalBuffTestChar : public Char {
public:
    bool act() override { return false; }
    const char* javaClassName() const override {
        return "com.spdtest.FatalBuffTestChar";
    }
};

namespace buffs {

class FatalTestBuff : public Buff {
public:
    static constexpr const char* kName = "com.spdtest.buffs.FatalTestBuff";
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
namespace messages = spd::game::com::shatteredpixel::shatteredpixeldungeon::
    messages;

// -- the cases: each one MUST abort ------------------------------------------

void caseDetachNullTarget() {
    buffs::FatalTestBuff b;  // target == nullptr
    b.detach();
}

void caseAttachUnmanaged() {
    const auto ch = std::make_shared<actors::FatalBuffTestChar>();
    buffs::FatalTestBuff b;  // stack instance: no shared owner
    b.attachTo(*ch);
}

void caseAppendNullTarget() {
    const spd::Ref<actors::Char> nullTarget;
    buffs::Buff::append<buffs::FatalTestBuff>(
        nullTarget, buffs::FatalTestBuff::kName);
}

void caseUnknownRegistryClass() {
    const auto ch = std::make_shared<actors::FatalBuffTestChar>();
    buffs::Buff::append<buffs::FatalTestBuff>(
        ch, "com.spdtest.buffs.DoesNotExist");
}

void caseDecimalFormatPattern() {
    messages::Messages::decimalFormat("###,###", 1234567.0);
}

void caseFormatUnknownConversion() {
    messages::Messages::format("%q", 1);
}

struct Case {
    const char* name;
    void (*fn)();
};

const Case kCases[] = {
    {"detach-null-target", caseDetachNullTarget},
    {"attach-unmanaged", caseAttachUnmanaged},
    {"append-null-target", caseAppendNullTarget},
    {"unknown-registry-class", caseUnknownRegistryClass},
    {"decimal-format-pattern", caseDecimalFormatPattern},
    {"format-unknown-conversion", caseFormatUnknownConversion},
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
        // Quote the exe path: the build dir may contain spaces.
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
