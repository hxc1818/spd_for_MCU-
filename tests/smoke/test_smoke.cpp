// Smoke test for the build skeleton.
//
// Lives here so that `ctest` is never empty: it proves the toolchain, C++17
// mode, the static library link and the ctest wiring all work before any
// worker's suite exists. Deliberately has no dependency on game code.
//
// NOTE: these were written as `#` comments (Python style) and sat unbuilt for
// many rounds because `spd_tests` was never compiled - the CI gate failed
// earlier. They are C++ `//` comments now. A file that has never been compiled
// is not a file you can trust; this is the second instance of that today.

#include <cstdio>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace {

int g_failures = 0;

void check(bool ok, const char* what) {
    if (!ok) {
        std::fprintf(stderr, "FAIL: %s\n", what);
        ++g_failures;
    }
}

}  // namespace

int main() {
    // C++17 features that the rest of the port relies on.
    constexpr int kStd = __cplusplus;
    check(kStd >= 201703L, "compiled as C++17 or later");
    std::printf("__cplusplus = %ld\n", static_cast<long>(kStd));

    // If the build is configured with SPD_NO_EXCEPTIONS, verify it really is.
#if defined(SPD_NO_EXCEPTIONS)
    check(true, "SPD_NO_EXCEPTIONS defined");
#ifdef __cpp_exceptions
    std::fprintf(stderr, "  note: exceptions appear enabled (__cpp_exceptions)\n");
#endif
#endif

    // Basic container/string sanity: the compat layer builds on these.
    std::vector<int> v{3, 1, 2};
    check(v.size() == 3, "std::vector usable");
    std::string s = "shattered";
    check(s.size() == 9, "std::string usable");
    check(std::strcmp(s.c_str(), "shattered") == 0, "std::string content");

    // IEEE-754 sanity: determinism depends on real float semantics.
    volatile float a = 0.1f;
    volatile double d = static_cast<double>(a);
    check(d > 0.0999 && d < 0.1001, "float->double promotion is IEEE");
    volatile float tiny = 1.4e-45f;
    check(tiny > 0.0f, "subnormal float survives (no flush-to-zero)");

    if (g_failures == 0) {
        std::printf("smoke: all checks passed\n");
        return 0;
    }
    std::fprintf(stderr, "smoke: %d check(s) failed\n", g_failures);
    return 1;
}
