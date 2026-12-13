// Parity test: C++ com.watabou.utils.PathFinder against Java's, on golden
// data generated from the UNMODIFIED upstream PathFinder.java.
//
// Reads tests/pathfinder/golden.txt, produced by GenPathFinderSamples.java
// (javac -sourcepath the real SPD-classes tree, so the oracle is the actual
// Java code, not a re-implementation) and cross-checked by
// VerifyPathFinderSamples.java before it is trusted. One record per line,
// single spaces, '#' comments:
//
//   map <name> <w> <h> <w*h bits, '1' = passable>
//   arrays <NEIGHBOURS4 x4> <NEIGHBOURS8 x8> <NEIGHBOURS9 x9>
//          <CIRCLE4 x4> <CIRCLE8 x8>
//   find <map> <from> <to> <ok> <len> [<cells>] <distsum> <d0..d5>
//   getstep <map> <from> <to> <step> <distsum> <d0..d5>
//   getstepback <map> <cur> <from> <la> <can> <step> <distsum> <passsum>
//               <d0..d5>
//   getstepbacktwice <map> <cur> <from> <la> <can> <step1> <passsum1>
//                    <step2> <passsum2> <distsum> <d0..d5>
//   builddist <map> <to> <distsum> <d0..d5>
//   builddistlimit <map> <to> <limit> <distsum> <d0..d5>
//
// CASE ORDER IS LOAD-BEARING: PathFinder state is static and a failed
// from==to call does not reset `distance` (Java checks from == to before
// the arraycopy, PathFinder.java:206), so those cases observe the previous
// case's field. Records are replayed strictly in file order against the same
// static state - the only faithful way to compare.
//
// The checksums are FNV-1a-64 with signed int widening, identical to the
// Java side's fold(), so a single mismatch localizes to one call's whole
// observable result: return value, full public distance field (callers read
// it directly, e.g. Challenge.java:122-123), and for getStepBack the
// passable array AFTER the call (the method mutates it and Dungeon.flee
// re-calls on the same array, Dungeon.java:1085-1090).
//
// No exceptions, no RTTI, no gtest: plain counters, nonzero exit on failure.

#include "game/com/watabou/utils/PathFinder.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace {

using spd::game::com::watabou::utils::BoolArray;
using spd::game::com::watabou::utils::PathFinder;

int g_failures = 0;
int g_checks = 0;
int g_records = 0;
int g_cases = 0;

std::string g_map;         // current map's name, from the last `map` record
BoolArray g_base;          // its passable cells

void fail(const char* what, long long got, long long want) {
    if (g_failures < 20) {
        std::printf("FAIL %s [%s]: got %lld want %lld\n", what, g_map.c_str(), got, want);
    }
    ++g_failures;
}

void failMsg(const std::string& what) {
    if (g_failures < 20) std::printf("FAIL %s\n", what.c_str());
    ++g_failures;
}

void checkEq(long long got, long long want, const char* what) {
    ++g_checks;
    if (got != want) fail(what, got, want);
}

// FNV-1a 64, identical to GenPathFinderSamples.fold().
inline uint64_t fold(uint64_t acc, uint64_t v) {
    acc ^= v;
    acc *= 0x100000001b3ULL;
    return acc;
}

// Checksum of the FULL public distance field. Java folds each `int v`
// widened to `long`, which is sign extension; MAX (0x7fffffff) and any
// hypothetical negative both fold bit-exactly only with the cast below.
uint64_t distSum() {
    uint64_t acc = 0xcbf29ce484222325ULL;
    for (int32_t v : PathFinder::distance) acc = fold(acc, (uint64_t)(int64_t)v);
    return acc;
}

// Checksum of a passable array AFTER a call (0/1 per cell).
uint64_t passSum(const BoolArray& p) {
    uint64_t acc = 0xcbf29ce484222325ULL;
    for (uint8_t b : p) acc = fold(acc, b ? 1u : 0u);
    return acc;
}

void checkSum(uint64_t got, long long want, const char* what) {
    ++g_checks;
    if (got != (uint64_t)want) {
        if (g_failures < 20) {
            std::printf("FAIL %s [%s]: got %llu want %lld\n",
                        what, g_map.c_str(), (unsigned long long)got, want);
        }
        ++g_failures;
    }
}

// --- strict token parsing --------------------------------------------------

std::vector<std::string> split(const char* s) {
    std::vector<std::string> out;
    const char* p = s;
    while (*p) {
        const char* q = std::strchr(p, ' ');
        if (!q) { out.push_back(std::string(p)); break; }
        if (q == p) { out.push_back(""); break; }          // double space
        out.push_back(std::string(p, (size_t)(q - p)));
        p = q + 1;
        if (*p == 0) { out.push_back(""); break; }         // trailing space
    }
    return out;
}

bool toLL(const std::string& t, long long& out) {
    if (t.empty()) return false;
    char* end = nullptr;
    out = std::strtoll(t.c_str(), &end, 10);
    return end && *end == 0;
}

long long asInt(const std::vector<std::string>& f, size_t i, const char* ctx) {
    long long v = 0;
    if (i >= f.size() || !toLL(f[i], v)) {
        failMsg(std::string("bad integer token in ") + ctx);
        return 0;
    }
    return v;
}

// A record is only valid for the map it names; a mismatch means the golden
// file's map/block structure is broken, which must not soft-pass.
bool mapMatches(const std::vector<std::string>& f) {
    if (f.size() < 2 || f[1] != g_map) {
        failMsg(std::string("record names map '") +
                (f.size() > 1 ? f[1] : "?") + "', current is '" + g_map + "'");
        return false;
    }
    return true;
}

// Compare d0..d5 (the generator's distHead(6)) against the live field.
void checkHead(const std::vector<std::string>& f, size_t base, const char* ctx) {
    for (int h = 0; h < 6; ++h) {
        if ((size_t)h >= PathFinder::distance.size()) break;
        checkEq(PathFinder::distance[h], asInt(f, base + (size_t)h, ctx), ctx);
    }
}

// In-range read of the live field for the structural checks below.
long long distAt(int i) {
    if (i < 0 || (size_t)i >= PathFinder::distance.size()) return -1;
    return PathFinder::distance[(size_t)i];
}

// --- record handlers -------------------------------------------------------

void doMap(const std::vector<std::string>& f) {
    if (f.size() != 5) { failMsg("map: token count"); return; }
    if (f[1].empty()) { failMsg("map: empty name"); return; }
    long long w = asInt(f, 2, "map width");
    long long h = asInt(f, 3, "map height");
    const std::string& bits = f[4];
    if ((long long)bits.size() != w * h) {
        failMsg("map: bits length vs width*height");
        return;
    }
    g_map = f[1];
    g_base.assign(bits.size(), 0);
    for (size_t i = 0; i < bits.size(); ++i) {
        if (bits[i] != '0' && bits[i] != '1') {
            failMsg("map: bit char is not 0/1");
            return;
        }
        g_base[i] = (bits[i] == '1') ? 1 : 0;
    }
    PathFinder::setMapSize((int)w, (int)h);
}

void doArrays(const std::vector<std::string>& f) {
    ++g_checks;
    if (f.size() != 34) { failMsg("arrays: token count"); return; }
    std::vector<int32_t>* tables[] = {
        &PathFinder::NEIGHBOURS4, &PathFinder::NEIGHBOURS8, &PathFinder::NEIGHBOURS9,
        &PathFinder::CIRCLE4, &PathFinder::CIRCLE8,
    };
    const size_t lens[] = {4, 8, 9, 4, 8};
    size_t p = 1;
    for (int t = 0; t < 5; ++t) {
        if (tables[t]->size() != lens[t]) {
            failMsg("arrays: public table length");
            return;
        }
        for (size_t i = 0; i < lens[t]; ++i, ++p) {
            checkEq((*tables[t])[i], asInt(f, p, "arrays entry"), "arrays entry");
        }
    }
}

void doFind(const std::vector<std::string>& f) {
    ++g_cases;
    if (!mapMatches(f)) return;
    long long from = asInt(f, 2, "find from");
    long long to = asInt(f, 3, "find to");
    long long wantOk = asInt(f, 4, "find ok");
    long long len = asInt(f, 5, "find len");
    if ((long long)f.size() != 13 + len) { failMsg("find: token count"); return; }

    BoolArray pass = g_base;
    PathFinder::Path path;
    bool ok = PathFinder::find((int)from, (int)to, pass, path);

    checkEq(ok ? 1 : 0, wantOk, "find ok");
    checkEq((long long)path.size(), len, "find path length");
    for (long long i = 0; i < len; ++i) {
        checkEq(path.get((int)i), asInt(f, 6 + (size_t)i, "find cell"), "find cell");
    }

    if (ok && len > 0) {
        // Structural, mirrors VerifyPathFinderSamples: the path must end at
        // `to` and every step strictly decreases the distance field the call
        // left behind - including the wrap-read step (a wrapped neighbour
        // wins only because its distance is smaller).
        checkEq(path.getLast(), to, "find ends at to");
        long long prev = from;
        int decreasing = 1;
        for (int32_t c : path) {
            if (!(distAt((int)c) >= 0 && distAt((int)c) < distAt((int)prev))) decreasing = 0;
            prev = c;
        }
        checkEq(decreasing, 1, "find path strictly decreases distance");
    }

    size_t sumIdx = 6 + (size_t)len;
    checkSum(distSum(), asInt(f, sumIdx, "find distsum"), "find distsum");
    checkHead(f, sumIdx + 1, "find head");
}

void doGetStep(const std::vector<std::string>& f) {
    ++g_cases;
    if (!mapMatches(f)) return;
    if (f.size() != 12) { failMsg("getstep: token count"); return; }
    long long from = asInt(f, 2, "getstep from");
    long long to = asInt(f, 3, "getstep to");
    long long want = asInt(f, 4, "getstep step");

    BoolArray pass = g_base;
    int step = PathFinder::getStep((int)from, (int)to, pass);

    checkEq(step, want, "getstep step");
    if (step != -1) {
        // Structural: a real step must strictly decrease distance.
        checkEq(distAt(step) >= 0 && distAt(step) < distAt((int)from) ? 1 : 0,
                1, "getstep step decreases distance");
    }
    checkSum(distSum(), asInt(f, 5, "getstep distsum"), "getstep distsum");
    checkHead(f, 6, "getstep head");
}

// getStepBack may only ever CLEAR passable cells (Java writes only
// `passable[n] = false`, PathFinder.java:163).
void checkOnlyCleared(const BoolArray& pass) {
    ++g_checks;
    if (pass.size() != g_base.size()) { failMsg("only-cleared: size changed"); return; }
    for (size_t i = 0; i < pass.size(); ++i) {
        if (pass[i] && !g_base[i]) { failMsg("only-cleared: a cell was set"); return; }
    }
}

void doGetStepBack(const std::vector<std::string>& f) {
    ++g_cases;
    if (!mapMatches(f)) return;
    if (f.size() != 15) { failMsg("getstepback: token count"); return; }
    long long cur = asInt(f, 2, "getstepback cur");
    long long from = asInt(f, 3, "getstepback from");
    long long la = asInt(f, 4, "getstepback lookahead");
    bool can = (f[5] == "1");
    long long want = asInt(f, 6, "getstepback step");

    BoolArray pass = g_base;
    int step = PathFinder::getStepBack((int)cur, (int)from, (int)la, pass, can);

    checkEq(step, want, "getstepback step");
    checkSum(distSum(), asInt(f, 7, "getstepback distsum"), "getstepback distsum");
    checkSum(passSum(pass), asInt(f, 8, "getstepback passsum"), "getstepback passsum");
    checkOnlyCleared(pass);
    checkHead(f, 9, "getstepback head");
}

// The Dungeon.flee shape (Dungeon.java:1085-1090): the second call must
// observe the first call's passable mutation, same array both times.
void doGetStepBackTwice(const std::vector<std::string>& f) {
    ++g_cases;
    if (!mapMatches(f)) return;
    if (f.size() != 17) { failMsg("getstepbacktwice: token count"); return; }
    long long cur = asInt(f, 2, "twice cur");
    long long from = asInt(f, 3, "twice from");
    long long la = asInt(f, 4, "twice lookahead");
    bool can = (f[5] == "1");

    BoolArray pass = g_base;
    int step1 = PathFinder::getStepBack((int)cur, (int)from, (int)la, pass, can);
    checkSum(passSum(pass), asInt(f, 7, "twice passsum1"), "twice passsum1");
    int step2 = PathFinder::getStepBack((int)cur, (int)from, (int)la, pass, can);

    checkEq(step1, asInt(f, 6, "twice step1"), "twice step1");
    checkEq(step2, asInt(f, 8, "twice step2"), "twice step2");
    checkSum(passSum(pass), asInt(f, 9, "twice passsum2"), "twice passsum2");
    checkSum(distSum(), asInt(f, 10, "twice distsum"), "twice distsum");
    checkOnlyCleared(pass);
    checkHead(f, 11, "twice head");
}

void doBuildDist(const std::vector<std::string>& f) {
    ++g_cases;
    if (!mapMatches(f)) return;
    if (f.size() != 10) { failMsg("builddist: token count"); return; }
    long long to = asInt(f, 2, "builddist to");

    BoolArray pass = g_base;
    PathFinder::buildDistanceMap((int)to, pass);

    checkSum(distSum(), asInt(f, 3, "builddist distsum"), "builddist distsum");
    checkHead(f, 4, "builddist head");
}

void doBuildDistLimit(const std::vector<std::string>& f) {
    ++g_cases;
    if (!mapMatches(f)) return;
    if (f.size() != 11) { failMsg("builddistlimit: token count"); return; }
    long long to = asInt(f, 2, "builddistlimit to");
    long long limit = asInt(f, 3, "builddistlimit limit");

    BoolArray pass = g_base;
    PathFinder::buildDistanceMap((int)to, pass, (int)limit);

    checkSum(distSum(), asInt(f, 4, "builddistlimit distsum"), "builddistlimit distsum");
    checkHead(f, 5, "builddistlimit head");

    // Structural, mirrors VerifyPathFinderSamples: the limit build returns
    // the moment it would write a value above `limit` (PathFinder.java:265),
    // so every non-sentinel value is <= limit, and a negative limit leaves
    // only the source set.
    int invariant = 1;
    for (size_t i = 0; i < PathFinder::distance.size(); ++i) {
        int32_t v = PathFinder::distance[i];
        if (limit < 0) {
            int32_t want = ((long long)i == to) ? 0 : INT32_MAX;
            if (v != want) invariant = 0;
        } else if (v > limit && v != INT32_MAX) {
            invariant = 0;
        }
    }
    checkEq(invariant, 1, "builddistlimit limit invariant");
}

}  // namespace

int main(int argc, char** argv) {
    std::string path = (argc > 1) ? argv[1] : "tests/pathfinder/golden.txt";
    std::FILE* f = std::fopen(path.c_str(), "rb");
    if (!f) {
        // ctest runs from the source root, so the relative path above is the
        // normal one; running the exe straight from build/bin/tests needs
        // the compiled-in source dir instead.
        path = SPD_SOURCE_DIR "/tests/pathfinder/golden.txt";
        f = std::fopen(path.c_str(), "rb");
    }
    if (!f) {
        std::printf("FAIL cannot open golden file (tried argv and SPD_SOURCE_DIR)\n");
        return 2;
    }

    char line[4096];
    while (std::fgets(line, sizeof(line), f)) {
        size_t len = std::strlen(line);
        while (len && (line[len - 1] == '\n' || line[len - 1] == '\r')) line[--len] = 0;
        if (len == 0 || line[0] == '#') continue;
        ++g_records;

        std::vector<std::string> f2 = split(line);
        if (f2.empty() || f2.back().empty()) { failMsg("malformed line (empty token)"); continue; }
        const std::string& op = f2[0];

        if (op == "map")                          doMap(f2);
        else if (op == "arrays")                  doArrays(f2);
        else if (op == "find")                    doFind(f2);
        else if (op == "getstep")                 doGetStep(f2);
        else if (op == "getstepback")            doGetStepBack(f2);
        else if (op == "getstepbacktwice")        doGetStepBackTwice(f2);
        else if (op == "builddist")               doBuildDist(f2);
        else if (op == "builddistlimit")          doBuildDistLimit(f2);
        else failMsg("unknown record: " + op);
    }
    std::fclose(f);

    std::printf("\n%d records, %d cases, %d checks, %d failures\n",
                g_records, g_cases, g_checks, g_failures);
    if (g_records == 0) {
        std::printf("FAIL golden file held no records - wrong path or bad format\n");
        return 2;
    }
    return g_failures ? 1 : 0;
}
