// Fatal-path tests for the Bundle save layer.
//
// WHY A SUBPROCESS
//   spd::throwJavaException() aborts the process; there is no catching it
//   (-fno-exceptions, by policy: an uncaught Java exception is a fatal bug
//   in the port, not a recoverable condition). A test that the abort HAPPENS
//   therefore cannot run in-process. Each case re-executes this same binary
//   as a child with the case name as argv[1]; the child walks into the fatal
//   call, and the parent only accepts "the child died" as a pass.
//
//   A child that walks into the case and somehow SURVIVES returns 42, a
//   sentinel no abort path can produce, so "the fatal call is missing" is
//   distinguishable from "the child crashed as expected".
//
// WHAT IS FATAL ON PURPOSE (see docs/SAVES.md for the full policy):
//   * get()/getCollection() on a member whose __className is missing or not
//     a registered Bundlable class -- Java reported-and-returned-null, which
//     let saves load with objects silently missing; we refuse loudly;
//   * toString()/getKeys()/remove()/write() on an isNull bundle -- Java NPE;
//   * the generated stub factory for a class with no C++ port yet -- a save
//     referencing it must not load with that object silently absent.
//
//   read() on malformed input is deliberately NOT here: it returns false and
//   reports, and that is pinned in test_bundle.cpp.

#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "compat/Bundle.h"

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <unistd.h>
#endif

namespace {

int g_failures = 0;

void check(bool ok, const char* what) {
    if (!ok) {
        std::fprintf(stderr, "FAIL: %s\n", what);
        ++g_failures;
    }
}

// A bundle that wraps no object at all, i.e. Java's `data == null`: what
// getBundle() hands back for a missing key.
spd::Bundle makeNullBundle() {
    spd::Bundle b;
    return b.getBundle("definitely-not-here");
}

bool readText(const char* text, spd::Bundle& out) {
    std::string bytes(text);
    return spd::Bundle::read(bytes, out);
}

// -- the cases: each one MUST abort -----------------------------------------

void caseGetMissingClassName() {
    spd::Bundle b;
    if (!readText("{\"m\":{\"hp\":1}}", b)) return;  // not fatal, not this case
    spd::Bundlable* obj = b.get("m");
    (void)obj;  // never reached
}

void caseGetUnknownClassName() {
    spd::Bundle b;
    if (!readText("{\"m\":{\"__className\":\"no.such.Class\",\"hp\":1}}", b))
        return;
    spd::Bundlable* obj = b.get("m");
    (void)obj;
}

void caseCollectionUnknownClassName() {
    spd::Bundle b;
    if (!readText("{\"c\":[{\"__className\":\"also.not.AClass\"}]}", b)) return;
    std::vector<spd::Bundlable*> coll = b.getCollection("c");
    (void)coll;
}

void caseWriteNullBundle() {
    spd::Bundle b = makeNullBundle();
    std::string out;
    (void)b.write(out);  // NPE parity: Java's write() only catches IOException
}

void caseToStringNullBundle() {
    spd::Bundle b = makeNullBundle();
    std::string s = b.toString();
    (void)s;
}

void caseGetKeysNullBundle() {
    spd::Bundle b = makeNullBundle();
    std::vector<std::string> keys = b.getKeys();
    (void)keys;
}

void caseRemoveNullBundle() {
    spd::Bundle b = makeNullBundle();
    (void)b.remove("x");
}

void caseUnportedStubFactory() {
    // A real class from the generated table that is STILL mapped to
    // unportedClass(): the stub factory aborts naming the class, so a save
    // referencing it cannot load with the object silently missing. Also
    // proves the generated table is linked into this test binary.
    //
    // Keep this name in sync with src/compat/bundle_class_registry.generated.cpp:
    // when the class gets a C++ port, pick another entry still wrapped in
    // unportedClass(...) -- otherwise this case silently stops being fatal.
    // (DriedRose was ported in Wave 30A; ChaoticCenser was ported in Wave 32A;
    // WallOfLight$LightWall was ported in Wave 34B; Quarterstaff$DefensiveStance
    // was ported in Wave 36B; MeleeWeapon$Charger was ported in Wave 37.)
    // Armor has no no-arg constructor, so the registry can never restore it
    // and its stub is permanent (see test_wave37_registry_parity).
    spd::Bundlable* obj = spd::newInstance(
        "com.shatteredpixel.shatteredpixeldungeon.items.armor.Armor");
    (void)obj;
}

struct Case {
    const char* name;
    void (*fn)();
};

const Case kCases[] = {
    {"get-missing-classname", caseGetMissingClassName},
    {"get-unknown-classname", caseGetUnknownClassName},
    {"collection-unknown-classname", caseCollectionUnknownClassName},
    {"write-null-bundle", caseWriteNullBundle},
    {"tostring-null-bundle", caseToStringNullBundle},
    {"getkeys-null-bundle", caseGetKeysNullBundle},
    {"remove-null-bundle", caseRemoveNullBundle},
    {"unported-stub-factory", caseUnportedStubFactory},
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
    return std::string(buf);
#endif
}

const int kSurvived = 42;   // child walked into the case and lived: a BUG
const int kBadCase = 43;    // parent handed the child an unknown case

int runChild(const char* name) {
    for (const Case& c : kCases) {
        if (std::string(c.name) == name) {
            std::fprintf(stderr, "fatal-case %s: entering\n", name);
            c.fn();
            // Reaching this means the "fatal" call was not fatal.
            std::fprintf(stderr, "fatal-case %s: SURVIVED, expected an abort\n",
                         name);
            return kSurvived;
        }
    }
    std::fprintf(stderr, "fatal-case: no such case '%s'\n", name);
    return kBadCase;
}

int runParent(const std::string& exe) {
    for (const Case& c : kCases) {
        // Quote the exe path: the build dir may contain spaces. Both cmd.exe
        // and /bin/sh accept "quoted path" args.
        std::string cmd = "\"" + exe + "\" " + c.name;
        int rc = std::system(cmd.c_str());
        bool died = rc != 0 && rc != kSurvived && rc != kBadCase;
        std::printf("  %-28s -> child exit %d (%s)\n", c.name, rc,
                    died ? "aborted as expected" : "DID NOT ABORT");
        check(died, (std::string("fatal case: ") + c.name +
                     " aborted the child process")
                        .c_str());
    }
    return g_failures == 0 ? 0 : 1;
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
