// Parity test: C++ java.util.Random against Java's, bit for bit.
//
// Reads tests/random/golden.txt, produced by GenJavaSamples.java running on a
// real JVM. Format, one record per line:
//
//   NAME SEED N LIMIT CHECKSUM v0 v1 ... v49
//   scramble INPUT OUTPUT
//
// Every value is an integer: int/long as decimal, and float/double as their
// RAW BIT PATTERNS. Comparing raw bits rather than decimal text removes float
// printing/parsing from the comparison entirely - the exact thing that made
// the save format non-portable, so it must not be load-bearing here either.
//
// No exceptions, no RTTI, no gtest: plain asserts and a nonzero exit on
// failure so it can be a ctest with no extra dependency.

#include "compat/java_random.h"

#include <cstdio>
#include <cstdint>
#include <cstring>
#include <cstdlib>
#include <string>
#include <vector>
#include <cmath>

namespace {

int g_failures = 0;
int g_checks = 0;
const char* g_file = "";

void fail(const char* what, long long got, long long want, size_t idx) {
    if (g_failures < 20) {
        std::printf("FAIL %s: index %zu got %lld want %lld\n",
                    what, idx, got, want);
    }
    ++g_failures;
}

// FNV-1a 64, identical to GenJavaSamples.checksum().
inline uint64_t fold(uint64_t acc, uint64_t v) {
    acc ^= v;
    acc *= 0x100000001b3ULL;
    return acc;
}

// Recompute the ordered checksum the Java side produced.
uint64_t checksumAll(const long long* vals, size_t n) {
    uint64_t acc = 0xcbf29ce484222325ULL;
    for (size_t i = 0; i < n; ++i) acc = fold(acc, (uint64_t)vals[i]);
    return acc;
}

// --- the four draw kinds the golden file can describe ---------------------

struct Drawer {
    spd::compat::JavaRandom rng;
    // Returns the value as an integer, exactly as the golden file stores it.
    virtual long long draw(const std::string& name, long long limit) = 0;
    virtual ~Drawer() {}
};

long long drawNextInt(const std::string&, long long, spd::compat::JavaRandom& r) {
    return (long long)(int32_t)r.nextInt();
}
long long drawNextIntBound(const std::string&, long long limit, spd::compat::JavaRandom& r) {
    return (long long)(int32_t)r.nextInt((int)limit);
}
long long drawNextLong(const std::string&, long long, spd::compat::JavaRandom& r) {
    return (long long)r.nextLong();
}
long long drawNextBoolean(const std::string&, long long, spd::compat::JavaRandom& r) {
    return r.nextBoolean() ? 1 : 0;
}
long long drawNextFloatBits(const std::string&, long long, spd::compat::JavaRandom& r) {
    float f = r.nextFloat();
    int32_t bits;
    std::memcpy(&bits, &f, sizeof(bits));
    return (long long)bits;
}
long long drawNextDoubleBits(const std::string&, long long, spd::compat::JavaRandom& r) {
    double d = r.nextDouble();
    int64_t bits;
    std::memcpy(&bits, &d, sizeof(bits));
    return (long long)bits;
}

using DrawFn = long long (*)(const std::string&, long long, spd::compat::JavaRandom&);

// name prefix -> draw function. The SPN wrapper cases are recomputed inline
// below because they are combinations, not single calls.
struct Method {
    const char* name;   // exact NAME field
    DrawFn fn;
};

const Method kMethods[] = {
    {"nextInt",             drawNextInt},
    {"nextLong",            drawNextLong},
    {"nextBoolean",         drawNextBoolean},
    {"nextFloatBits",       drawNextFloatBits},
    {"nextDoubleBits",      drawNextDoubleBits},
    // nextIntBound<N> handled by prefix match
};

// SPD-classes/.../utils/Random.java scrambleSeed, MX3 by Jon Maiga.
long long spnScramble(long long seed) {
    uint64_t s = (uint64_t)seed;
    s ^= s >> 32;   // Java >>> on a long is an unsigned shift
    s *= 0xbea225f9eb34556dULL;
    s ^= s >> 29;
    s *= 0xbea225f9eb34556dULL;
    s ^= s >> 32;
    s *= 0xbea225f9eb34556dULL;
    s ^= s >> 29;
    return (long long)s;
}

// The SPN wrapper cases. Kept in one place so the Java side and this side are
// visibly the same formulas.
long long spnDraw(const std::string& name, spd::compat::JavaRandom& r, long long& limitOut) {
    // These consume the generator in a fixed order; keep it identical to
    // GenJavaSamples.java or the streams diverge immediately.
    if (name == "spnIntRange5_10") {
        limitOut = 0;
        return 5 + r.nextInt(10 - 5 + 1);
    }
    if (name == "spnNormalIntRange0_10") {
        limitOut = 0;
        float f1 = r.nextFloat();
        float f2 = r.nextFloat();
        return (long long)(int)((f1 + f2) * (10 - 0 + 1) / 2.0f);
    }
    if (name == "spnOneIn4") {
        limitOut = 0;
        return (r.nextInt(4) == 0) ? 1 : 0;
    }
    return -123456789;
}

bool isSpnCase(const std::string& n) {
    return n == "spnIntRange5_10" || n == "spnNormalIntRange0_10" ||
           n == "spnOneIn4";
}

}  // namespace

int main(int argc, char** argv) {
    const char* path = (argc > 1) ? argv[1] : "tests/random/golden.txt";
    g_file = path;

    std::FILE* f = std::fopen(path, "rb");
    if (!f) {
        std::printf("FAIL cannot open %s\n", path);
        return 2;
    }

    char line[8192];
    int records = 0;
    int scrambleVectors = 0;

    while (std::fgets(line, sizeof(line), f)) {
        // Trim
        size_t len = std::strlen(line);
        while (len && (line[len - 1] == '\n' || line[len - 1] == '\r')) line[--len] = 0;
        if (len == 0 || line[0] == '#') continue;

        if (std::strncmp(line, "scramble ", 9) == 0) {
            long long in = 0, want = 0;
            if (std::sscanf(line + 9, "%lld %lld", &in, &want) != 2) continue;
            long long got = spnScramble(in);
            ++g_checks;
            if (got != want) fail("scrambleSeed", got, want, (size_t)scrambleVectors);
            ++scrambleVectors;
            continue;
        }

        // NAME SEED N LIMIT CHECKSUM then up to 50 values
        char name[64] = {0};
        long long seed = 0, n = 0, limit = 0;
        unsigned long long wantSum = 0;
        int consumed = 0;
        if (std::sscanf(line, "%63s %lld %lld %lld %llu%n",
                        name, &seed, &n, &limit, &wantSum, &consumed) != 5) {
            continue;
        }

        // Parse the first-up-to-50 sample values after the checksum.
        std::vector<long long> firstFew;
        {
            const char* p = line + consumed;
            for (int i = 0; i < 50; ++i) {
                char* endp = nullptr;
                long long v = std::strtoll(p, &endp, 10);
                if (endp == p) break;
                firstFew.push_back(v);
                p = endp;
            }
        }

        std::string sname(name);
        spd::compat::JavaRandom rng;
        // Java's seeded ctor applies the 48-bit mask internally. The SPN
        // wrapper cases additionally construct new Random(scramble(seed)); the
        // plain java.util.Random cases construct new Random(seed).
        rng.setSeed(isSpnCase(sname) ? spnScramble(seed) : seed);

        // Pick the draw function.
        DrawFn fn = nullptr;
        for (const Method& m : kMethods) {
            if (sname == m.name) { fn = m.fn; break; }
        }
        long long bound = limit;
        if (!fn) {
            if (sname.rfind("nextIntBound", 0) == 0) fn = drawNextIntBound;
        }

        const bool spn = isSpnCase(sname);
        if (!fn && !spn) {
            std::printf("SKIP unknown method in golden: %s\n", name);
            continue;
        }

        // Recompute all N values and the checksum; also compare the head.
        std::vector<long long> got;
        got.reserve((size_t)n);
        for (long long i = 0; i < n; ++i) {
            long long v;
            if (spn) {
                long long dummy = 0;
                v = spnDraw(sname, rng, dummy);
            } else {
                v = fn(sname, bound, rng);
            }
            got.push_back(v);
        }

        ++g_checks;
        uint64_t gotSum = checksumAll(got.data(), got.size());
        if (gotSum != wantSum) {
            // Find the first divergence to make the failure actionable.
            size_t first = 0;
            for (; first < got.size() && first < firstFew.size(); ++first) {
                if (got[first] != firstFew[first]) break;
            }
            std::printf("FAIL %s seed=%lld: checksum %llu != %llu (first divergence at index %zu)\n",
                        name, seed, (unsigned long long)gotSum, wantSum, first);
            ++g_failures;
            continue;
        }

        // Checked the checksum; also verify the head so a partial match is visible.
        for (size_t i = 0; i < firstFew.size() && i < got.size(); ++i) {
            ++g_checks;
            if (got[i] != firstFew[i]) fail(name, got[i], firstFew[i], i);
        }

        ++records;
    }
    std::fclose(f);

    std::printf("\n%d records, %d scramble vectors, %d checks, %d failures\n",
                records, scrambleVectors, g_checks, g_failures);
    if (records == 0) {
        std::printf("FAIL golden file held no records - wrong path or bad format\n");
        return 2;
    }
    return g_failures ? 1 : 0;
}
