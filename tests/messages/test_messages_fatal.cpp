// Fatal-path tests for the Messages text layer.
//
// WHY A SUBPROCESS
//   spd::throwJavaException() aborts the process and the tree is built
//   -fno-exceptions, so a test that the abort HAPPENS cannot run in-process.
//   Each case re-executes this same binary as a child with the case name as
//   argv[1]; the child walks into the fatal call and the parent only accepts
//   "the child died" as a pass. A child that survives returns 42, so a
//   missing fatal path is distinguishable from an expected crash.
//
// THE CASES are exactly the ones the Java golden harness reports as rejected
// by real Java (GenMessagesGolden.fatalCases), plus the three DecimalFormat
// patterns the port deliberately refuses (Java accepts grouping / exponent /
// negative subpatterns; the game's own patterns never use them). Keeping the
// list in sync is manual, like the golden file itself.

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
#include <string>

#include "compat/java_format.h"
#include "compat/java_string.h"

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <unistd.h>
#endif

namespace {

using spd::FormatArg;
using spd::String;
using spd::formatArgs;

void fmt(const char* spec, std::initializer_list<FormatArg> args) {
    (void)formatArgs(String(spec), args.begin(), args.size());
}

void decfmt(const char* pattern, double value) {
    (void)spd::decimalFormat(String(pattern), value, '.');
}

// -- the cases: each one MUST abort -----------------------------------------

void casePlusHex() { fmt("%+x", {FormatArg(255)}); }
void caseGroupHex() { fmt("%,x", {FormatArg(255)}); }
void caseAltDecimal() { fmt("%#d", {FormatArg(255)}); }
void casePrecisionDecimal() { fmt("%.3d", {FormatArg(5)}); }
void caseMinusZero() { fmt("%-05d", {FormatArg(5)}); }
void casePlusSpace() { fmt("%+ d", {FormatArg(5)}); }
void caseZeroString() { fmt("%0s", {FormatArg("x")}); }
void caseDecimalDouble() { fmt("%d", {FormatArg(5.0)}); }
void caseFloatInt() { fmt("%f", {FormatArg(5)}); }
void caseHexChar() { fmt("%x", {FormatArg('A')}); }
void caseDecimalChar() { fmt("%d", {FormatArg('A')}); }
void caseOctalChar() { fmt("%o", {FormatArg('A')}); }
void caseIndexMissing() {
    fmt("%5$s", {FormatArg("a"), FormatArg("b")});
}
void caseMissingArg() { fmt("%s", {}); }
void caseDangling() { fmt("abc%", {}); }
void caseUnknownConversion() { fmt("%q", {FormatArg(5)}); }
void caseRelativeIndex() { fmt("%<d", {FormatArg(5)}); }
void caseUpperF() { fmt("%F", {FormatArg(1.0)}); }
void caseIndexPrecisionDecimal() { fmt("%1$.2d", {FormatArg(5)}); }
void caseDuplicateMinus() { fmt("%--d", {FormatArg(5)}); }
void caseDecfmtGrouping() { decfmt("###,###", 1234567.0); }
void caseDecfmtExponent() { decfmt("0.00E0", 1.5); }
void caseDecfmtNegativeSubpattern() { decfmt("#.##;(#.##)", 1.5); }

struct Case {
    const char* name;
    void (*fn)();
};

const Case kCases[] = {
    {"plus-hex", casePlusHex},
    {"group-hex", caseGroupHex},
    {"alt-decimal", caseAltDecimal},
    {"precision-decimal", casePrecisionDecimal},
    {"minus-zero", caseMinusZero},
    {"plus-space", casePlusSpace},
    {"zero-string", caseZeroString},
    {"decimal-double", caseDecimalDouble},
    {"float-int", caseFloatInt},
    {"hex-char", caseHexChar},
    {"decimal-char", caseDecimalChar},
    {"octal-char", caseOctalChar},
    {"index-missing", caseIndexMissing},
    {"missing-arg", caseMissingArg},
    {"dangling-percent", caseDangling},
    {"unknown-conversion", caseUnknownConversion},
    {"relative-index", caseRelativeIndex},
    {"upper-F", caseUpperF},
    {"index-precision-decimal", caseIndexPrecisionDecimal},
    {"duplicate-minus", caseDuplicateMinus},
    {"decfmt-grouping", caseDecfmtGrouping},
    {"decfmt-exponent", caseDecfmtExponent},
    {"decfmt-negative-subpattern", caseDecfmtNegativeSubpattern},
};

int g_failures = 0;

void check(bool ok, const char* what) {
    if (!ok) {
        std::fprintf(stderr, "FAIL: %s\n", what);
        ++g_failures;
    }
}

// -- re-exec plumbing (same shape as tests/bundle/test_bundle_fatal.cpp) ----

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

const int kSurvived = 42;  // child walked into the case and lived: a BUG
const int kBadCase = 43;   // parent handed the child an unknown case

int runChild(const char* name) {
    for (const Case& c : kCases) {
        if (std::string(c.name) == name) {
            std::fprintf(stderr, "fatal-case %s: entering\n", name);
            c.fn();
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
        const std::string cmd = "\"" + exe + "\" " + c.name;
        const int rc = std::system(cmd.c_str());
        const bool died = rc != 0 && rc != kSurvived && rc != kBadCase;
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

    const std::string exe = selfExePath();
    if (exe.empty()) {
        std::fprintf(stderr, "FAIL: cannot locate this binary for re-exec\n");
        return 1;
    }
    return runParent(exe);
}
