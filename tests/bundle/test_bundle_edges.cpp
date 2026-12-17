// Edge-case tests for the Bundle save layer (src/compat/Bundle.cpp): the
// corners the main suite (test_bundle.cpp) does not pin.
//
// WHAT THIS PINS, and where each expectation comes from
//
//  Every expectation marked (J) below was checked against a real JVM (Java
//  21.0.9) running the corresponding java.lang / org.json expression, not
//  against intuition:
//    * org.json's getters coerce like Java casts: a Long read as int keeps the
//      low 32 bits (J: Long.intValue), a double read as int/long saturates at
//      Integer/Long.MIN/MAX (J: narrowing cast), and a fractional number
//      truncates toward zero;
//    * Integer.parseInt / Long.parseLong: optional sign, leading zeros,
//      range-checked, no surrounding whitespace (J);
//    * Double.parseDouble: surrounding whitespace trimmed, exact "NaN" /
//      "Infinity" / "-Infinity", a trailing f F d D suffix on the numeric
//      forms, and hex floats only with a binary exponent (J). This one was a
//      real gap: getFloat used to reject "NaN", "1.5f" and " 1.5 ";
//    * optString: missing and JSON-null members read "", everything else is
//      coerced through toString (J).
//
//  KNOWN DIVERGENCES deliberately NOT asserted here (they would pin the port's
//  current behaviour as if it were Java's):
//    * getString of a FLOATING member: Java uses Float/Double.toString
//      ("1.0", "1.0E21"), the port uses the shortest round-trip spelling
//      ("1", "1e+21"). Exact parity is impossible without a float tag in
//      json::Value (a same-session Java Float prints as Float.toString, a
//      reloaded one as Double.toString -- one C++ double storage cannot know
//      which); the save/load contract is about values, not their spelling.
//    * json::Value's dump of a non-finite number writes "null" (json.h
//      documents this; org.json refuses to write such a value at all).
//    * Bundle::read rejects trailing data after the JSON value, while Java's
//      JSONTokener ignores it (the port is deliberately stricter; the main
//      suite pins the rejection).
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cmath>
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

void check(bool ok, const char* what) {
    ++g_checks;
    if (!ok) {
        std::fprintf(stderr, "FAIL: %s\n", what);
        ++g_failures;
    }
}

void checkEq(long long got, long long want, const char* what) {
    ++g_checks;
    if (got != want) {
        std::fprintf(stderr, "FAIL: %s (got %lld, want %lld)\n", what, got, want);
        ++g_failures;
    }
}

int32_t floatToBits(float f) {
    int32_t bits;
    std::memcpy(&bits, &f, sizeof(bits));
    return bits;
}

bool readText(const char* text, spd::Bundle& out) {
    std::string bytes(text);
    return spd::Bundle::read(bytes, out);
}

// A Bundlable in a save-realistic dotted namespace, registered below.
class EdgeHero : public spd::Bundlable {
public:
    int hp = 0;
    void restoreFromBundle(spd::Bundle& b) override { hp = b.getInt("hp"); }
    void storeInBundle(spd::Bundle& b) const override { b.putInt("hp", hp); }
    const char* javaClassName() const override { return "com.edges.Hero"; }
};

class EdgeMob : public spd::Bundlable {
public:
    int dmg = 0;
    void restoreFromBundle(spd::Bundle& b) override { dmg = b.getInt("dmg"); }
    void storeInBundle(spd::Bundle& b) const override { b.putInt("dmg", dmg); }
    const char* javaClassName() const override { return "com.edges.Mob"; }
};

// Static-init registration, the generated table's own mechanism. Unique names
// so this file never depends on (or pollutes) the game registry.
const bool kHeroRegistered = SPD_REGISTER_CLASS("com.edges.Hero", EdgeHero);
const bool kMobRegistered = SPD_REGISTER_CLASS("com.edges.Mob", EdgeMob);

}  // namespace

int main() {
    // ==================================================================
    // 1. Constants, fresh bundles, and the isNull bundle
    // ==================================================================
    check(std::strcmp(spd::Bundle::DEFAULT_KEY, "key") == 0,
          "DEFAULT_KEY is Java's \"key\"");
    check(std::strcmp(spd::Bundle::CLASS_NAME, "__className") == 0,
          "CLASS_NAME is Java's \"__className\"");
    {
        spd::Bundle fresh;
        check(!fresh.isNull(), "a fresh Bundle wraps an object");
        check(fresh.getKeys().empty(), "a fresh Bundle has no keys");
        check(!fresh.contains("x"), "contains on an empty Bundle");

        spd::Bundle null = fresh.getBundle("missing");
        check(null.isNull(), "getBundle of a missing key is isNull");
        // Every read on an isNull bundle is Java's opt* on a null data: the
        // port returns the zero value instead of NPE-ing (Bundle.cpp header).
        checkEq(null.getInt("x"), 0, "getInt on an isNull Bundle");
        checkEq(null.getLong("x"), 0, "getLong on an isNull Bundle");
        checkEq((long long)null.getFloat("x"), 0, "getFloat on an isNull Bundle");
        check(!null.getBoolean("x"), "getBoolean on an isNull Bundle");
        check(null.getString("x").empty(), "getString on an isNull Bundle");
        check(null.getClass("x") == nullptr, "getClass on an isNull Bundle");
        checkEq(null.getEnum("x", nullptr, 0), 0, "getEnum on an isNull Bundle");
        check(null.getIntArray("x").empty(), "getIntArray on an isNull Bundle");
        check(null.getBundleArray().empty(),
              "getBundleArray on an isNull Bundle");
        check(null.getCollection("x").empty(),
              "getCollection on an isNull Bundle");
        check(null.get("x") == nullptr, "get on an isNull Bundle is null");
        check(!null.contains("x"), "contains on an isNull Bundle");

        spd::Bundle copy = null;  // deep copy of a null root
        check(copy.isNull(), "copying an isNull Bundle stays isNull");
        spd::Bundle assigned;
        assigned = null;
        check(assigned.isNull(), "assigning an isNull Bundle stays isNull");
        assigned = assigned;  // self-assignment must not free the tree
        check(assigned.isNull(), "self-assignment of an isNull Bundle");
    }

    // ==================================================================
    // 2. Number members read through the Java cast semantics (J)
    // ==================================================================
    {
        spd::Bundle b;
        check(readText("{\"bigInt\":2147483648,\"wrap\":4294967297,"
                       "\"negWrap\":-4294967297,\"huge\":1e300,\"nhuge\":-1e300,"
                       "\"frac\":2.9,\"nfrac\":-2.9,\"hugeExp\":1e999,"
                       "\"negZero\":-0}",
                       b),
              "read the numeric-cast fixture");

        // long -> int is Long.intValue: the low 32 bits, not saturation.
        checkEq(b.getInt("bigInt"), -2147483648, "getInt(2147483648) wraps to INT_MIN");
        checkEq(b.getLong("bigInt"), 2147483648LL, "getLong keeps 2147483648");
        checkEq(b.getInt("wrap"), 1, "getInt(4294967297) is the low 32 bits");
        checkEq(b.getLong("wrap"), 4294967297LL, "getLong keeps 4294967297");
        checkEq(b.getInt("negWrap"), -1, "getInt(-4294967297) is -1");
        checkEq(b.getLong("negWrap"), -4294967297LL, "getLong keeps -4294967297");

        // double -> int/long saturates; NaN (impossible in JSON text) is 0.
        checkEq(b.getInt("huge"), 2147483647, "getInt(1e300) saturates at INT_MAX");
        checkEq(b.getLong("huge"), 9223372036854775807LL,
                "getLong(1e300) saturates at Long.MAX");
        checkEq(b.getInt("nhuge"), -2147483648, "getInt(-1e300) saturates at INT_MIN");
        checkEq(b.getLong("nhuge"), -9223372036854775807LL - 1,
                "getLong(-1e300) saturates at Long.MIN");
        // strtod parses 1e999 as +inf, exactly like Double.valueOf does, and
        // Java's cast of infinity saturates.
        checkEq(b.getInt("hugeExp"), 2147483647, "getInt(Infinity) saturates");
        checkEq(b.getLong("hugeExp"), 9223372036854775807LL,
                "getLong(Infinity) saturates");

        checkEq(b.getInt("frac"), 2, "getInt(2.9) truncates toward zero");
        checkEq(b.getInt("nfrac"), -2, "getInt(-2.9) truncates toward zero");
        checkEq(b.getLong("frac"), 2, "getLong(2.9) truncates toward zero");

        // The "-0" lexeme is org.json's special-cased Double: the sign bit
        // survives, while the integer reads see zero.
        check(floatToBits(b.getFloat("negZero")) == (int32_t)0x80000000u,
              "getFloat(-0) keeps the sign bit");
        checkEq(b.getInt("negZero"), 0, "getInt(-0) is 0");
    }

    // ==================================================================
    // 3. String -> int/long: Integer.parseInt / Long.parseLong (J)
    // ==================================================================
    {
        spd::Bundle b;
        check(readText("{\"imax\":\"2147483647\",\"imin\":\"-2147483648\","
                       "\"iover\":\"2147483648\",\"plus\":\"+5\","
                       "\"lead0\":\"007\",\"sp\":\" 5\",\"ps\":\"5 \","
                       "\"empty\":\"\",\"minus\":\"-\","
                       "\"lmax\":\"9223372036854775807\","
                       "\"lmin\":\"-9223372036854775808\","
                       "\"lover\":\"9223372036854775808\","
                       "\"lunder\":\"-9223372036854775809\","
                       "\"llead\":\"0009223372036854775807\","
                       "\"hex\":\"0x10\",\"exp\":\"1e3\"}",
                       b),
              "read the string-parse fixture");

        checkEq(b.getInt("imax"), 2147483647, "parseInt(INT_MAX)");
        checkEq(b.getInt("imin"), -2147483647 - 1, "parseInt(INT_MIN)");
        checkEq(b.getInt("iover"), 0, "parseInt(INT_MAX+1) fails -> 0");
        checkEq(b.getInt("plus"), 5, "parseInt accepts a leading +");
        checkEq(b.getInt("lead0"), 7, "parseInt accepts leading zeros");
        checkEq(b.getInt("sp"), 0, "parseInt rejects leading whitespace");
        checkEq(b.getInt("ps"), 0, "parseInt rejects trailing whitespace");
        checkEq(b.getInt("empty"), 0, "parseInt rejects the empty string");
        checkEq(b.getInt("minus"), 0, "parseInt rejects a lone sign");

        checkEq(b.getLong("lmax"), 9223372036854775807LL, "parseLong(Long.MAX)");
        checkEq(b.getLong("lmin"), -9223372036854775807LL - 1, "parseLong(Long.MIN)");
        checkEq(b.getLong("lover"), 0, "parseLong(Long.MAX+1) fails -> 0");
        checkEq(b.getLong("lunder"), 0, "parseLong(Long.MIN-1) fails -> 0");
        checkEq(b.getLong("llead"), 9223372036854775807LL,
                "parseLong accepts leading zeros up to Long.MAX");
        checkEq(b.getLong("hex"), 0, "parseLong rejects hex");
        checkEq(b.getLong("exp"), 0, "parseLong rejects an exponent");
    }

    // ==================================================================
    // 4. String -> float: Double.parseDouble (J)
    // ==================================================================
    {
        spd::Bundle b;
        check(readText("{\"plain\":\"1.5\",\"nan\":\"NaN\",\"inf\":\"Infinity\","
                       "\"ninf\":\"-Infinity\",\"pnan\":\"+NaN\","
                       "\"sfx\":\"1.5f\",\"sfxD\":\"1.5D\","
                       "\"padded\":\" 1.5 \",\"hexp\":\"0x1p3\","
                       "\"hexNoP\":\"0x10\",\"under\":\"1_0\","
                       "\"lower\":\"nan\",\"inff\":\"Infinityf\","
                       "\"dot\":\".\",\"twoDots\":\"1..2\",\"e3\":\"1e3\","
                       "\"empty\":\"\"}",
                       b),
              "read the double-parse fixture");

        check(floatToBits(b.getFloat("plain")) == floatToBits(1.5f),
              "parseDouble(1.5)");
        check(std::isnan(b.getFloat("nan")), "parseDouble(NaN)");
        check(std::isinf(b.getFloat("inf")) && b.getFloat("inf") > 0,
              "parseDouble(Infinity)");
        check(std::isinf(b.getFloat("ninf")) && b.getFloat("ninf") < 0,
              "parseDouble(-Infinity)");
        check(std::isnan(b.getFloat("pnan")), "parseDouble(+NaN)");
        check(floatToBits(b.getFloat("sfx")) == floatToBits(1.5f),
              "parseDouble accepts the f suffix");
        check(floatToBits(b.getFloat("sfxD")) == floatToBits(1.5f),
              "parseDouble accepts the D suffix");
        check(floatToBits(b.getFloat("padded")) == floatToBits(1.5f),
              "parseDouble trims surrounding whitespace");
        check(floatToBits(b.getFloat("hexp")) == floatToBits(8.0f),
              "parseDouble(0x1p3) is 8");
        checkEq((long long)floatToBits(b.getFloat("hexNoP")), 0,
                "parseDouble(0x10) fails (Java needs the p exponent)");
        checkEq((long long)floatToBits(b.getFloat("under")), 0,
                "parseDouble rejects underscores");
        checkEq((long long)floatToBits(b.getFloat("lower")), 0,
                "parseDouble rejects lowercase nan");
        checkEq((long long)floatToBits(b.getFloat("inff")), 0,
                "parseDouble rejects a suffix on Infinity");
        checkEq((long long)floatToBits(b.getFloat("dot")), 0,
                "parseDouble rejects a lone dot");
        checkEq((long long)floatToBits(b.getFloat("twoDots")), 0,
                "parseDouble rejects two dots");
        check(floatToBits(b.getFloat("e3")) == floatToBits(1000.0f),
              "parseDouble(1e3)");
        checkEq((long long)floatToBits(b.getFloat("empty")), 0,
                "parseDouble rejects the empty string");
    }

    // getFloatArray uses the same parse for string elements, and optDouble's
    // 0.0 for elements of any other unusable type.
    {
        spd::Bundle b;
        check(readText("{\"f\":[\"NaN\",\"0x1p3\",\"1.5f\",\"junk\",true,null,"
                       "2.5]}",
                       b),
              "read the float-array fixture");
        std::vector<float> got = b.getFloatArray("f");
        checkEq((long long)got.size(), 7, "float array length");
        if (got.size() == 7) {
            check(std::isnan(got[0]), "float array parses NaN");
            check(floatToBits(got[1]) == floatToBits(8.0f), "float array parses hex");
            check(floatToBits(got[2]) == floatToBits(1.5f), "float array parses a suffix");
            checkEq((long long)floatToBits(got[3]), 0, "float array: junk is 0");
            checkEq((long long)floatToBits(got[4]), 0, "float array: bool is 0");
            checkEq((long long)floatToBits(got[5]), 0, "float array: null is 0");
            check(floatToBits(got[6]) == floatToBits(2.5f), "float array keeps numbers");
        }
    }

    // ==================================================================
    // 5. optString coercion: only the spellings Java and the port agree on
    // ==================================================================
    {
        spd::Bundle b;
        check(readText("{\"i\":5,\"l\":4294967297,\"t\":true,\"f\":false,"
                       "\"o\":{\"x\":9},\"a\":[1,2],\"n\":null}",
                       b),
              "read the optString fixture");
        check(b.getString("i") == "5", "optString(Integer)");
        check(b.getString("l") == "4294967297", "optString(Long)");
        check(b.getString("t") == "true", "optString(Boolean.TRUE)");
        check(b.getString("f") == "false", "optString(Boolean.FALSE)");
        check(b.getString("o") == "{\"x\":9}", "optString(JSONObject)");
        check(b.getString("a") == "[1,2]", "optString(JSONArray)");
        check(b.getString("n").empty(), "optString(JSON null) is \"\"");
        check(b.getString("missing").empty(), "optString(missing) is \"\"");
    }

    // ==================================================================
    // 6. Arrays: strict elements (whole array abandoned) vs opt elements
    // ==================================================================
    {
        spd::Bundle b;
        check(readText("{\"ints\":[1,\"2\",3.9],\"badInt\":[1,null],"
                       "\"boolInt\":[true],\"longs\":[1,\"9223372036854775807\",1.9],"
                       "\"bools\":[true,\"TRUE\",\"false\",false],"
                       "\"badBool\":[null],\"strs\":[\"a\",\"b\"],"
                       "\"badStr\":[1],\"empty\":[],\"scalar\":7,"
                       "\"objs\":[{\"x\":1},{\"x\":2}],\"badObj\":[null]}",
                       b),
              "read the array fixture");

        std::vector<int> ints = b.getIntArray("ints");
        check(ints.size() == 3 && ints[0] == 1 && ints[1] == 2 && ints[2] == 3,
              "int array: number, numeric string, truncating double");
        check(b.getIntArray("badInt").empty(),
              "int array: a null element abandons the array (Java outer catch)");
        check(b.getIntArray("boolInt").empty(), "int array: a bool abandons");
        check(b.getIntArray("empty").empty(), "int array: empty stays empty");
        check(b.getIntArray("scalar").empty(), "int array: non-array is empty");

        std::vector<int64_t> longs = b.getLongArray("longs");
        check(longs.size() == 3 && longs[0] == 1 &&
                  longs[1] == 9223372036854775807LL && longs[2] == 1,
              "long array: number, Long.MAX string, truncating double");

        std::vector<bool> bools = b.getBooleanArray("bools");
        check(bools.size() == 4 && bools[0] && bools[1] && !bools[2] && !bools[3],
              "bool array: bools and case-insensitive strings");
        check(b.getBooleanArray("badBool").empty(),
              "bool array: a null element abandons");

        std::vector<std::string> strs = b.getStringArray("strs");
        check(strs.size() == 2 && strs[0] == "a" && strs[1] == "b",
              "string array round-trip");
        check(b.getStringArray("badStr").empty(),
              "string array: a number element abandons (no coercion)");

        std::vector<spd::Bundle> objs = b.getBundleArray("objs");
        check(objs.size() == 2 && objs[0].getInt("x") == 1 &&
                  objs[1].getInt("x") == 2,
              "bundle array elements");
        check(b.getBundleArray("badObj").empty(),
              "bundle array: a null element abandons");
    }

    // ==================================================================
    // 7. Class arrays: the "class " prefix, unknown names, aliases
    // ==================================================================
    {
        spd::Bundle::clearAliasesForTest();
        spd::Bundle::addAlias("com.edges.Hero", "com.edges.OldHero");
        spd::Class* hero = spd::findClass("com.edges.Hero");
        check(hero != nullptr, "fixture class registered");
        check(spd::findClass("com.edges.OldHero") == hero,
              "findClass resolves an alias");

        spd::Bundle b;
        check(readText("{\"arr\":[\"class com.edges.Hero\",\"com.edges.Hero\","
                       "\"com.edges.OldHero\",\"java.lang.String\",\"\"]}",
                       b),
              "read the class-array fixture");
        std::vector<spd::Class*> got = b.getClassArray("arr");
        checkEq((long long)got.size(), 5, "class array length");
        if (got.size() == 5) {
            check(got[0] == hero, "getClassArray strips the \"class \" prefix");
            check(got[1] == hero, "getClassArray resolves a bare name");
            check(got[2] == hero, "getClassArray resolves an alias");
            check(got[3] == nullptr, "getClassArray: unknown name is null");
            check(got[4] == nullptr, "getClassArray: empty name is null");
        }

        spd::Bundle cls;
        cls.putString("c", "class com.edges.OldHero");
        check(cls.getClass("c") == hero, "getClass resolves an alias");

        spd::Bundle bad;
        check(readText("{\"arr\":[1]}", bad), "read the bad class-array fixture");
        check(bad.getClassArray("arr").empty(),
              "class array: a non-string element abandons");
        spd::Bundle::clearAliasesForTest();
    }

    // ==================================================================
    // 8. Enums: getEnum falls back to index 0, putEnum bounds
    // ==================================================================
    {
        static const char* const kNames[] = {"AWAKE", "ASLEEP", "CONFUSED"};
        spd::Bundle b;
        check(readText("{\"ok\":\"ASLEEP\",\"nope\":\"NOPE\",\"num\":7,"
                       "\"nul\":null}",
                       b),
              "read the enum fixture");
        checkEq(b.getEnum("ok", kNames, 3), 1, "getEnum exact match");
        checkEq(b.getEnum("nope", kNames, 3), 0, "getEnum unknown -> 0");
        checkEq(b.getEnum("num", kNames, 3), 0, "getEnum non-string -> 0");
        checkEq(b.getEnum("nul", kNames, 3), 0, "getEnum null member -> 0");
        checkEq(b.getEnum("missing", kNames, 3), 0, "getEnum missing -> 0");
        checkEq(b.getEnum("ok", nullptr, 3), 0, "getEnum null names -> 0");
        checkEq(b.getEnum("ok", kNames, 0), 0, "getEnum zero count -> 0");

        static const char* const kTerminated[] = {"A", "B", "C", nullptr};
        spd::Bundle e;
        e.putString("keep", "old");
        e.putEnum("zero", kTerminated, 0);
        e.putEnum("two", kTerminated, 2);
        e.putEnum("oob", kTerminated, 3);   // past the end: writes nothing
        e.putEnum("neg", kTerminated, -1);  // negative: writes nothing
        e.putEnum("nullNames", nullptr, 0);
        e.putEnum("keep", kTerminated, 3);  // out of range keeps the old value
        check(e.getString("zero") == "A", "putEnum index 0");
        check(e.getString("two") == "C", "putEnum index 2");
        check(!e.contains("oob"), "putEnum past the end writes nothing");
        check(!e.contains("neg"), "putEnum negative index writes nothing");
        check(!e.contains("nullNames"), "putEnum null names writes nothing");
        check(e.getString("keep") == "old",
              "putEnum out of range keeps the previous value");
        e.putEnum("null", (const char*)nullptr);
        check(!e.contains("null"), "putEnum(null name) writes nothing");
    }

    // ==================================================================
    // 9. Null writes: org.json's put(key, null) removes, except where the
    //    Java code guards `if (value != null)` and writes nothing at all
    // ==================================================================
    {
        spd::Bundle b;
        b.putString("s", "x");
        b.putString("s", (const char*)nullptr);
        check(!b.contains("s"), "putString(null) removes the key");

        b.putClass("c", spd::findClass("com.edges.Hero"));
        b.putClass("c", nullptr);
        check(!b.contains("c"), "putClass(null) removes the key");

        spd::Bundle sub;
        sub.putInt("k", 1);
        b.putBundle("sub", sub);
        spd::Bundle nullSub = b.getBundle("missing");
        b.putBundle("sub", nullSub);
        check(!b.contains("sub"), "putBundle(null Bundle) removes the key");

        b.putString("f", "old");
        b.putBundlable("f", nullptr);
        check(b.getString("f") == "old",
              "putBundlable(null) writes nothing (Java's `if (object != null)`)");

        b.putCollection("coll", std::vector<spd::Bundlable*>());
        check(b.contains("coll"), "putCollection(empty) writes an empty array");
        check(b.getBundleArray("coll").empty(), "empty collection reads back empty");
    }

    // ==================================================================
    // 10. contains / remove / getKeys ordering
    // ==================================================================
    {
        spd::Bundle b;
        check(readText("{\"a\":null,\"b\":1}", b), "read the member fixture");
        check(!b.contains("a"), "contains(JSON null) is false");
        check(b.contains("b"), "contains(live member) is true");
        check(b.remove("a"), "remove(JSON null member) succeeds");
        check(!b.remove("a"), "remove twice fails");
        check(!b.remove("missing"), "remove(missing) fails");
        std::vector<std::string> keys = b.getKeys();
        check(keys.size() == 1 && keys[0] == "b",
              "getKeys drops a removed member");

        spd::Bundle o;
        o.putInt("b", 1);
        o.putInt("a", 2);
        o.putInt("c", 3);
        o.putInt("a", 4);  // overwrite keeps position
        o.remove("a");
        o.putInt("a", 5);  // re-added at the end
        keys = o.getKeys();
        check(keys.size() == 3 && keys[0] == "b" && keys[1] == "c" &&
                  keys[2] == "a",
              "remove drops the entry; re-put appends at the end");
    }

    // =================================================================
    // 11. read(): accepted edges and the liberal-reader superset
    // =================================================================
    {
        spd::Bundle b;
        check(readText("{}", b), "read an empty object");
        check(b.getKeys().empty(), "empty object has no keys");

        check(readText("[]", b), "read an empty top-level array");
        check(b.contains(spd::Bundle::DEFAULT_KEY),
              "empty array is wrapped under DEFAULT_KEY");
        check(b.getBundleArray().empty(), "wrapped empty array reads empty");

        check(readText("[{\"x\":1},{\"x\":2}]", b), "read a top-level array");
        std::vector<spd::Bundle> items = b.getBundleArray();
        check(items.size() == 2 && items[1].getInt("x") == 2,
              "top-level array elements under DEFAULT_KEY");

        check(readText("{\"a\":1,\"a\":2}", b), "read duplicate keys");
        check(b.getKeys().size() == 1 && b.getInt("a") == 2,
              "duplicate keys: last value wins, one member");

        // The documented liberal superset (json.h, docs/SAVES.md).
        check(readText("\xef\xbb\xbf{}", b), "a UTF-8 BOM is skipped");
        check(readText("// comment\n{\"a\":1}", b), "// comments are accepted");
        check(readText("/* c */{\"a\":1}", b), "/* */ comments are accepted");
        check(readText("{a:1}", b), "unquoted keys are accepted");
        check(readText("{\"a\":1,}", b), "a trailing object comma is accepted");
        check(readText("[1,2,]", b), "a trailing array comma is accepted");
        check(readText("{\"a\":'single'}", b), "single quotes are accepted");
        check(b.getString("a") == "single", "single-quoted value");
    }

    // ==================================================================
    // 12. write/read round-trip: every member kind, plain and gzip
    // ==================================================================
    {
        spd::Bundle b;
        b.putBool("bool", true);
        b.putInt("int", -42);
        b.putLong("long", 1099511627776LL);
        b.putFloat("float", 0.1f);
        b.putFloat("negZero", -0.0f);
        b.putString("string", "snowman \xE2\x98\x83 </b> & \"q\" \\s /x");
        b.putString("controls", std::string("\x01\x1f\t\n\r\b\f", 7));
        const int intArr[] = {3, -1, 0};
        b.putIntArray("intArr", intArr, 3);
        const float floatArr[] = {0.1f, -0.0f, 1.0f / 3.0f};
        b.putFloatArray("floatArr", floatArr, 3);
        const std::string strArr[2] = {"a", "b"};
        b.putStringArray("strArr", strArr, 2);
        EdgeHero hero;
        hero.hp = 7;
        b.putBundlable("hero", &hero);
        std::vector<spd::Bundlable*> list{&hero, nullptr};
        b.putCollection("list", list);
        spd::Bundle sub;
        sub.putInt("deep", 99);
        b.putBundle("sub", sub);

        std::string plain;
        check(b.write(plain, false), "plain write");
        spd::Bundle back;
        check(spd::Bundle::read(plain, back), "plain read");
        check(back.getBoolean("bool"), "round-trip bool");
        checkEq(back.getInt("int"), -42, "round-trip int");
        checkEq(back.getLong("long"), 1099511627776LL, "round-trip long");
        check(floatToBits(back.getFloat("float")) == floatToBits(0.1f),
              "round-trip float bits");
        check(floatToBits(back.getFloat("negZero")) == (int32_t)0x80000000u,
              "round-trip -0.0f bits");
        check(back.getString("string") ==
                  "snowman \xE2\x98\x83 </b> & \"q\" \\s /x",
              "round-trip string keeps escapes decoded");
        check(back.getString("controls") == std::string("\x01\x1f\t\n\r\b\f", 7),
              "round-trip control characters");
        check(back.getIntArray("intArr").size() == 3 &&
                  back.getIntArray("intArr")[1] == -1,
              "round-trip int array");
        check(floatToBits(back.getFloatArray("floatArr")[0]) == floatToBits(0.1f),
              "round-trip float array");
        check(back.getStringArray("strArr").size() == 2, "round-trip string array");
        spd::Bundlable* restored = back.get("hero");
        check(restored != nullptr &&
                  static_cast<EdgeHero*>(restored)->hp == 7,
              "round-trip Bundlable");
        delete restored;
        std::vector<spd::Bundlable*> coll = back.getCollection("list");
        check(coll.size() == 1,
              "round-trip collection skips the null");
        for (spd::Bundlable* o : coll) delete o;
        checkEq(back.getBundle("sub").getInt("deep"), 99, "round-trip nested bundle");

        // write -> read -> write is byte-stable for our own output.
        std::string plain2;
        check(back.write(plain2, false), "re-write");
        check(plain == plain2, "plain write/read/write is byte-stable");

        std::string gz;
        check(b.write(gz), "gzip write");
        check(spd::gzip::looksCompressed(gz.data(), gz.size()),
              "gzip write starts with the magic");
        spd::Bundle fromGz;
        check(spd::Bundle::read(gz, fromGz), "gzip read");
        check(fromGz.getString("string") == back.getString("string"),
              "gzip round-trip value");
        std::string gz2;
        check(fromGz.write(gz2), "gzip re-write");
        check(spd::Bundle::read(gz2, fromGz), "gzip re-read");
    }

    // ==================================================================
    // 13. Deep copy of a nested tree and ownership of setJsonValue
    // ==================================================================
    {
        spd::Bundle deep;
        deep.putInt("v", 42);
        for (int i = 0; i < 64; ++i) {
            spd::Bundle outer;
            outer.putBundle("child", deep);
            deep = outer;
        }
        spd::Bundle copy = deep;
        spd::Bundle walk = copy;
        for (int i = 0; i < 64; ++i) walk = walk.getBundle("child");
        checkEq(walk.getInt("v"), 42, "64-level nested copy keeps the value");
        copy.putInt("extra", 1);
        check(!deep.contains("extra"), "nested copy does not alias the original");

        spd::json::Value* tree = spd::json::Value::makeObject();
        tree->putInt("k", 7);
        spd::Bundle owned;
        owned.setJsonValue(tree);
        check(owned.jsonValue() == tree, "setJsonValue adopts the tree");
        checkEq(owned.getInt("k"), 7, "adopted tree is readable");
        owned.setJsonValue(nullptr);
        check(owned.isNull(), "setJsonValue(null) clears the tree");
    }

    std::printf("\nbundle edges: %d checks, %d failures\n", g_checks, g_failures);
    if (g_failures == 0) {
        std::printf("bundle edges: all checks passed\n");
        return 0;
    }
    return 1;
}
