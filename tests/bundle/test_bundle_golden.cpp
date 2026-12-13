// Cross-implementation golden test for the Bundle save layer.
//
// WHAT THIS PINS
//   tests/bundle/golden/ holds blobs written by the REAL Java implementation:
//   com.watabou.utils.Bundle + the game's pinned org.json 20170516 +
//   java.util.zip gzip, produced by tests/bundle/java (GenJavaBundle.java,
//   which self-verifies through the real reader before writing a byte).
//
//   This test loads both blobs with spd::Bundle::read() and asserts every
//   fixture value: the Java -> C++ half of the save-format contract. It runs
//   automatically under ctest ("bundle.golden") and is the only test that
//   exercises the port against bytes the reference implementation actually
//   produced -- parser strictness, org.json's liberal coercions, the gzip
//   container, reflection-by-name, all of it, with no hand-written JSON
//   anywhere in sight.
//
//   The C++ -> Java half is manual (it needs a JDK): run this binary with
//   --emit <file> to re-serialise the same fixture with OUR writer and gzip,
//   then load that blob in the real Java Bundle:
//
//     java -Dfile.encoding=UTF-8 -cp build/golden-classes \
//         com.goldenbundle.VerifyJavaBundle <file>
//
//   OK there means a save written by the port loads in the reference
//   implementation with identical meaning. See tests/bundle/java/README.md.
//
// MEMBER ORDER
//   org.json serialises a HashMap, so the order of members inside a
//   Java-written blob is neither insertion order nor stable across JDK
//   builds. This test asserts VALUES BY KEY only, never member order. (One
//   exception: the member COUNT is pinned, so a parser that dropped or
//   duplicated a member cannot pass silently.)
//
// THE PINNED -0 DIVERGENCE (docs/SAVES.md has the full story)
//   Java writes -0.0f as the integer-looking lexeme "-0", and org.json READS
//   "-0" back as a Double, because stringToValue() special-cases the literal
//   (org.json 20170516, JSONObject.java: "-0".equals(string)). The sign bit
//   therefore survives in Java. The frozen json.cpp parser routes "-0"
//   through strtoll, so the C++ side parses integral +0 and floatnegz /
//   floatArr[1] read as +0.0f, 0x00000000. Everything else in these blobs
//   round-trips bit-exact. If json.cpp ever adopts the org.json special
//   case, flip the two pinned expectations to 0x80000000 (kBitsNegZ).
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/gzip.h"

namespace {

int g_failures = 0;
int g_checks = 0;
const char* g_blob = "?";  // which blob a failing check came from

void check(bool ok, const char* what) {
    ++g_checks;
    if (!ok) {
        std::fprintf(stderr, "FAIL [%s]: %s\n", g_blob, what);
        ++g_failures;
    }
}

void checkEq(long long got, long long want, const char* what) {
    ++g_checks;
    if (got != want) {
        std::fprintf(stderr, "FAIL [%s]: %s (got %lld, want %lld)\n", g_blob,
                     what, got, want);
        ++g_failures;
    }
}

// --- fixture: the same GoldenItem the Java harness writes -------------------
//
// Same dotted Java name as GenJavaBundle$GoldenItem, because the blobs
// reference it by __className and the registry resolves by string. The Java
// class is NOT in the generated table (it lives under tests/, not in the
// game's trees), so this registration is the whole reason it resolves.

const char* const kGoldenName = "com.goldenbundle.GenJavaBundle$GoldenItem";
const char* const kJavaLangString = "java.lang.String";

class GoldenItem : public spd::Bundlable {
public:
    int count = 0;
    float ratio = 0.0f;
    std::string label;

    GoldenItem() {}
    GoldenItem(int c, float r, const char* l) : count(c), ratio(r), label(l) {}

    void restoreFromBundle(spd::Bundle& b) override {
        count = b.getInt("count");
        ratio = b.getFloat("ratio");
        label = b.getString("label");
    }
    void storeInBundle(spd::Bundle& b) const override {
        b.putInt("count", count);
        b.putFloat("ratio", ratio);
        b.putString("label", label);
    }
    const char* javaClassName() const override { return kGoldenName; }
};

// Registration at static-init time, the generated table's own mechanism.
const bool kGoldenRegistered = SPD_REGISTER_CLASS(kGoldenName, GoldenItem);

// --- the fixture's pinned float bits ----------------------------------------

const int32_t kBits01 = 0x3dcccccd;               // 0.1f
const int32_t kBitsThird = 0x3eaaaaab;            // 1/3f
const int32_t kBitsSub = 0x00000001;              // 1.4e-45f, Float.MIN_VALUE
const int32_t kBitsHalf = 0x3f000000;             // 0.5f
const int32_t kBitsQuarter = 0x3e800000;          // 0.25f
const int32_t kBitsNeg3Half = (int32_t)0xbfc00000;  // -1.5f

// The Java fixture string, byte for byte: U+2603 as raw UTF-8 (E2 98 83),
// exactly as org.json wrote it into the blobs (it escapes only controls,
// U+0080..U+00A0 and U+2000..U+2100 -- not this one).
const char* const kStringFixture = "snowman \xE2\x98\x83 </b> & \"q\" \\s /x";
const char* const kSnow = "snow \xE2\x98\x83";

int32_t floatToBits(float f) {
    int32_t bits;
    std::memcpy(&bits, &f, sizeof(bits));
    return bits;
}

// --- small file helpers (ctest runs from the source root) -------------------

bool readFile(const char* path, std::string* out) {
    std::FILE* f = std::fopen(path, "rb");
    if (!f) return false;
    if (std::fseek(f, 0, SEEK_END) != 0) {
        std::fclose(f);
        return false;
    }
    long len = std::ftell(f);
    if (len < 0) {
        std::fclose(f);
        return false;
    }
    std::rewind(f);
    out->assign((size_t)len, '\0');
    size_t got = len > 0 ? std::fread(&(*out)[0], 1, (size_t)len, f) : 0;
    std::fclose(f);
    return got == (size_t)len;
}

bool writeFile(const char* path, const std::string& bytes) {
    std::FILE* f = std::fopen(path, "wb");
    if (!f) return false;
    size_t put = bytes.empty() ? 0 : std::fwrite(bytes.data(), 1, bytes.size(), f);
    std::fclose(f);
    return put == bytes.size();
}

// --- the shared verifier: every fixture value, by key ------------------------
//
// Applied to (a) the Java gzip blob, (b) the Java plain blob, and (c) our own
// --emit output read back (mirroring GenJavaBundle's self-check).

void verifyValues(const spd::Bundle& b) {
    checkEq(b.getInt("int"), 4242, "int");
    checkEq(b.getInt("negint"), -17, "negint");
    checkEq(b.getLong("long"), 1099511627776LL, "long (2^40)");
    checkEq(b.getLong("longmin"), INT64_MIN, "longmin (Long.MIN_VALUE)");

    check(floatToBits(b.getFloat("float01")) == kBits01, "float01 bit-exact");
    // PINNED DIVERGENCE -- see the file header and docs/SAVES.md. Java wrote
    // "-0"; org.json reads that as a Double and keeps the sign, our frozen
    // parser reads integral +0. 0x80000000 is the value Java sees.
    check(floatToBits(b.getFloat("floatnegz")) == 0,
          "floatnegz reads as +0.0f (pinned: the \"-0\" lexeme)");
    check(floatToBits(b.getFloat("floatthird")) == kBitsThird,
          "floatthird bit-exact");
    check(floatToBits(b.getFloat("floatsub")) == kBitsSub,
          "floatsub (smallest subnormal) bit-exact");

    check(b.getBoolean("bool"), "bool");
    check(!b.getBoolean("boolfalse"), "boolfalse");
    check(b.getString("string") == kStringFixture,
          "string: snowman, </b>, quotes, backslash, slash");

    static const char* const kEnumNames[] = {"AWAKE", "WRATH", "CONFUSED"};
    checkEq(b.getEnum("enum", kEnumNames, 3), 1, "enum restores WRATH");

    // Member count: everything the Java fixture wrote arrived. (Count only;
    // order is org.json HashMap order and is never asserted.)
    checkEq((long long)b.getKeys().size(), 22,
            "all 22 fixture members arrived");

    // -- reflection by name -------------------------------------------------
    spd::Bundlable* item = b.get("item");
    check(item != nullptr, "item restores through the registry");
    if (item) {
        GoldenItem* g = static_cast<GoldenItem*>(item);  // registry said so
        checkEq(g->count, 7, "item.count");
        check(floatToBits(g->ratio) == kBitsHalf, "item.ratio bit-exact");
        check(g->label == "hero", "item.label");
        delete item;
    }

    std::vector<spd::Bundlable*> coll = b.getCollection("list");
    checkEq((long long)coll.size(), 2,
            "list has 2 items (Java skipped the null on write)");
    if (coll.size() == 2) {
        GoldenItem* a = static_cast<GoldenItem*>(coll[0]);
        GoldenItem* c = static_cast<GoldenItem*>(coll[1]);
        checkEq(a->count, 1, "list[0].count");
        check(floatToBits(a->ratio) == kBitsQuarter, "list[0].ratio");
        check(a->label == "a", "list[0].label");
        checkEq(c->count, 2, "list[1].count");
        check(floatToBits(c->ratio) == kBitsNeg3Half, "list[1].ratio");
        check(c->label == "b", "list[1].label");
    }
    for (spd::Bundlable* o : coll) delete o;

    // -- class spellings ----------------------------------------------------
    check(b.getString("cls") == std::string("class ") + kGoldenName,
          "cls carries the \"class <name>\" spelling (Class.toString)");
    spd::Class* cls = b.getClass("cls");
    check(cls != nullptr && std::strcmp(cls->name, kGoldenName) == 0,
          "getClass strips the prefix and resolves");

    std::vector<spd::Class*> clsArr = b.getClassArray("clsArr");
    checkEq((long long)clsArr.size(), 2, "clsArr length");
    if (clsArr.size() == 2) {
        check(clsArr[0] != nullptr &&
                  std::strcmp(clsArr[0]->name, kGoldenName) == 0,
              "clsArr[0] resolves from its bare name");
        check(clsArr[1] == nullptr,
              "clsArr[1] (java.lang.String) resolves to null, never fatal");
    }

    // -- arrays -------------------------------------------------------------
    std::vector<int> intArr = b.getIntArray("intArr");
    check(intArr.size() == 3 && intArr[0] == 3 && intArr[1] == 1 &&
              intArr[2] == 2,
          "intArr");

    std::vector<int64_t> longArr = b.getLongArray("longArr");
    check(longArr.size() == 3 && longArr[0] == 1099511627776LL &&
              longArr[1] == -7 && longArr[2] == INT64_MIN,
          "longArr (incl. Long.MIN_VALUE through the text)");

    std::vector<float> floatArr = b.getFloatArray("floatArr");
    check(floatArr.size() == 4, "floatArr length");
    if (floatArr.size() == 4) {
        check(floatToBits(floatArr[0]) == kBits01, "floatArr[0] bit-exact");
        // PINNED DIVERGENCE (same as floatnegz above): Java's "-0".
        check(floatToBits(floatArr[1]) == 0,
              "floatArr[1] reads as +0.0f (pinned)");
        check(floatToBits(floatArr[2]) == kBitsThird, "floatArr[2] bit-exact");
        check(floatToBits(floatArr[3]) == kBitsSub, "floatArr[3] bit-exact");
    }

    std::vector<bool> boolArr = b.getBooleanArray("boolArr");
    check(boolArr.size() == 2 && boolArr[0] && !boolArr[1], "boolArr");

    std::vector<std::string> strArr = b.getStringArray("strArr");
    check(strArr.size() == 2 && strArr[0] == "a</b>" && strArr[1] == kSnow,
          "strArr (Java escaped the '/' after '<'; we accept both)");

    // -- nested bundle --------------------------------------------------------
    spd::Bundle sub = b.getBundle("sub");
    checkEq(sub.getInt("deep"), 99, "sub.deep");
    check(sub.getString("name") == "nested", "sub.name");
}

// --- the emit side: the same fixture, authored by OUR writer -----------------

spd::Bundle buildFixture() {
    spd::Bundle b;
    b.putInt("int", 4242);
    b.putInt("negint", -17);
    b.putLong("long", (int64_t)1 << 40);
    b.putLong("longmin", INT64_MIN);
    b.putFloat("float01", 0.1f);
    b.putFloat("floatnegz", -0.0f);
    b.putFloat("floatthird", 1.0f / 3.0f);
    b.putFloat("floatsub", 1.4e-45f);
    b.putBool("bool", true);
    b.putBool("boolfalse", false);
    b.putString("string", kStringFixture);
    static const char* const kEnumNames[] = {"AWAKE", "WRATH", "CONFUSED"};
    b.putEnum("enum", kEnumNames, 1);

    GoldenItem item(7, 0.5f, "hero");
    b.putBundlable("item", &item);

    GoldenItem a(1, 0.25f, "a");
    GoldenItem c(2, -1.5f, "b");
    std::vector<spd::Bundlable*> list;
    list.push_back(&a);
    list.push_back(nullptr);  // Java parity: skipped on write
    list.push_back(&c);
    b.putCollection("list", list);

    // putClass wants a registry entry. putClassArray only reads ->name, so a
    // stack entry stands in for java.lang.String, which the registry must NOT
    // know (the consumer direction pins it resolving to null).
    spd::Class* goldenCls = spd::findClass(kGoldenName);
    b.putClass("cls", goldenCls);
    const spd::Class strCls = {kJavaLangString, nullptr};
    const spd::Class* const clsArr[2] = {goldenCls, &strCls};
    b.putClassArray("clsArr", clsArr, 2);

    const int intArr[3] = {3, 1, 2};
    b.putIntArray("intArr", intArr, 3);
    const int64_t longArr[3] = {(int64_t)1 << 40, -7, INT64_MIN};
    b.putLongArray("longArr", longArr, 3);
    const float floatArr[4] = {0.1f, -0.0f, 1.0f / 3.0f, 1.4e-45f};
    b.putFloatArray("floatArr", floatArr, 4);
    const bool boolArr[2] = {true, false};
    b.putBooleanArray("boolArr", boolArr, 2);
    const std::string strArr[2] = {"a</b>", kSnow};
    b.putStringArray("strArr", strArr, 2);

    spd::Bundle sub;
    sub.putInt("deep", 99);
    sub.putString("name", "nested");
    b.putBundle("sub", sub);
    return b;
}

int emitMode(const char* outPath) {
    g_blob = "emit";
    check(spd::findClass(kGoldenName) != nullptr,
          "fixture class registered at static init");

    spd::Bundle b = buildFixture();
    std::string gz;
    check(b.write(gz), "gzip write (the game's compressByDefault)");
    check(spd::gzip::looksCompressed(gz.data(), gz.size()),
          "emitted blob is a gzip member");

    // Self-check with OUR reader first: mirrors GenJavaBundle, which refuses
    // to write blobs its own reader cannot round-trip. Same pinned -0
    // expectation as the Java blobs: our reader reads our own "-0" as +0.
    spd::Bundle back;
    if (spd::Bundle::read(gz, back)) {
        verifyValues(back);
    } else {
        check(false, "our reader accepts our own blob");
    }

    // Two load-bearing wire spellings, pinned on the plain text (our writer
    // is insertion-ordered, so the members are where we put them):
    //   * -0 keeps its sign on the wire -- this is what lets the REAL Java
    //     reader restore 0x80000000 in VerifyJavaBundle (org.json's "-0"
    //     special case reads it back as a Double);
    //   * Long.MIN_VALUE spelled exactly, the lexeme strtoll must accept.
    std::string plain;
    check(b.write(plain, false), "plain write for the spelling pins");
    check(plain.find("\"floatnegz\":-0,") != std::string::npos,
          "our writer puts the -0 sign on the wire");
    check(plain.find("\"longmin\":-9223372036854775808") != std::string::npos,
          "our writer spells Long.MIN_VALUE exactly");

    check(writeFile(outPath, gz), "wrote the blob");

    std::printf("\nbundle.golden emit: %d checks, %d failures\n", g_checks,
                g_failures);
    if (g_failures == 0) {
        std::printf("wrote %s (%u gzip bytes)\n", outPath, (unsigned)gz.size());
        std::printf("verify in the real Java Bundle:\n");
        std::printf("  java -Dfile.encoding=UTF-8 -cp build/golden-classes "
                    "com.goldenbundle.VerifyJavaBundle %s\n",
                    outPath);
        return 0;
    }
    return 1;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc >= 2 && std::strcmp(argv[1], "--emit") == 0) {
        if (argc < 3) {
            std::fprintf(stderr, "FAIL: --emit needs an output path\n");
            return 2;
        }
        return emitMode(argv[2]);
    }

    // ctest runs from the source root; argv[1]/argv[2] override the blob
    // paths the way tests/random's golden test does.
    const char* gzPath =
        (argc > 1) ? argv[1] : "tests/bundle/golden/golden.bundle";
    const char* plainPath =
        (argc > 2) ? argv[2] : "tests/bundle/golden/golden_plain.json";

    check(spd::findClass(kGoldenName) != nullptr,
          "fixture class registered at static init");

    std::string bytes;
    if (!readFile(gzPath, &bytes)) {
        std::printf("FAIL cannot open %s (run from the source root, or pass "
                    "the path as argv[1])\n",
                    gzPath);
        return 2;
    }
    check(spd::gzip::looksCompressed(bytes.data(), bytes.size()),
          "the committed gzip blob starts with the gzip magic");
    g_blob = "java gzip blob";
    spd::Bundle gzBundle;
    if (spd::Bundle::read(bytes, gzBundle)) {
        verifyValues(gzBundle);
    } else {
        check(false, "read() accepts the Java gzip blob");
    }

    if (!readFile(plainPath, &bytes)) {
        std::printf("FAIL cannot open %s (run from the source root, or pass "
                    "the path as argv[2])\n",
                    plainPath);
        return 2;
    }
    check(!spd::gzip::looksCompressed(bytes.data(), bytes.size()),
          "the committed plain blob is not gzip");
    g_blob = "java plain blob";
    spd::Bundle plainBundle;
    if (spd::Bundle::read(bytes, plainBundle)) {
        verifyValues(plainBundle);
    } else {
        check(false, "read() accepts the Java plain blob");
    }

    std::printf("\nbundle.golden: %d checks, %d failures\n", g_checks,
                g_failures);
    if (g_failures == 0) {
        std::printf("bundle.golden: all checks passed\n");
        return 0;
    }
    return 1;
}
