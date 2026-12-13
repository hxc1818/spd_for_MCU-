// Unit tests for the Bundle save layer (src/compat/Bundle.cpp + the
// generated class registry).
//
// WHAT THIS PINS, and why each section would fail if someone "improved" the
// layer:
//
//  1. Registry mechanics: function-local-static registry, duplicate
//     registration is a loud no-op, alias resolution, the link anchor that
//     keeps the generated table inside a static library.
//  2. Deep copy: Bundle owns its json::Value; a copied Bundle must not alias
//     the original tree (json::Value is noncopyable, so this exercises the
//     file-local cloneValue()).
//  3. __className FIRST: putBundlable/putCollection write it before
//     storeInBundle runs, and our insertion-ordered DOM keeps it first.
//     Level.java's restore depends on reading that key; a refactor that
//     writes it later would still "work" but change the pinned save shape.
//  4. opt* semantics: wrong-type members read as the zero of the requested
//     type, exactly like org.json's optBoolean/optInt/optLong/optDouble/
//     optString (including their string-coercion edge cases), instead of
//     throwing.
//  5. Class spelling asymmetry: put(key, Class) writes
//     "class fully.qualified.Name"; put(key, Class[]) writes the BARE
//     names. Both are Java's own behaviour and getClass/getClassArray
//     rely on it.
//  6. Floats: bit-exact round-trip through write/parse, subnormals
//     included, and org.json's "non-finite values are refused" rule.
//  7. read()/write(): gzip sniffing, top-level array wrapping under
//     DEFAULT_KEY, malformed input returns false (never fatal).
//  8. Fatal policy lives in test_bundle_fatal.cpp (subprocess), because
//     throwJavaException aborts the process; this file only covers what
//     must NOT abort.
//
// Java golden interop (a real JVM writing and reading these blobs) is
// test_bundle_golden.cpp + tests/bundle/golden/.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/gzip.h"
#include "compat/json.h"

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
        std::fprintf(stderr, "FAIL: %s (got %lld, want %lld)\n", what, got,
                      want);
        ++g_failures;
    }
}

// --- fixtures: Bundlables in a save-realistic dotted namespace ----------

class Hero : public spd::Bundlable {
public:
    int hp = 0;
    int atk = 0;
    std::string name;

    void restoreFromBundle(spd::Bundle& b) override {
        hp = b.getInt("hp");
        atk = b.getInt("atk");
        name = b.getString("name");
    }
    void storeInBundle(spd::Bundle& b) const override {
        b.putInt("hp", hp);
        b.putInt("atk", atk);
        b.putString("name", name);
    }
    const char* javaClassName() const override { return "com.testbundle.Hero"; }
};

class Mob : public spd::Bundlable {
public:
    int dmg = 0;

    void restoreFromBundle(spd::Bundle& b) override { dmg = b.getInt("dmg"); }
    void storeInBundle(spd::Bundle& b) const override { b.putInt("dmg", dmg); }
    const char* javaClassName() const override { return "com.testbundle.Mob"; }
};

int32_t floatToBits(float f) {
    int32_t bits;
    std::memcpy(&bits, &f, sizeof(bits));
    return bits;
}

bool readText(const char* text, spd::Bundle& out) {
    std::string bytes(text);
    return spd::Bundle::read(bytes, out);
}

}  // namespace

// Registration at static-init time, the way generated and hand-written tables
// both use it. Namespace scope on purpose: the macro declares the bool.
namespace {
const bool kHeroRegistered = SPD_REGISTER_CLASS("com.testbundle.Hero", Hero);
const bool kMobRegistered = SPD_REGISTER_CLASS("com.testbundle.Mob", Mob);
}

int main() {
    // ------------------------------------------------------------------
    // 1. Registry: the generated table is linked in (the anchor reference
    //    in registeredClassCount() must pull it out of the static library),
    //    and the hand-registered fixtures are present.
    // ------------------------------------------------------------------
    check(spd::registeredClassCount() > 0,
          "generated class registry is linked in (registeredClassCount > 0)");
    check(spd::findClass("com.testbundle.Hero") != nullptr,
          "fixture Hero registered at static init");
    check(spd::newInstance("com.testbundle.Mob") != nullptr,
          "newInstance constructs a registered class");
    {
        spd::Bundlable* obj = spd::newInstance("com.testbundle.Mob");
        check(obj != nullptr && std::strcmp(obj->javaClassName(),
                                            "com.testbundle.Mob") == 0,
              "newInstance returns the right class (no RTTI: name check)");
        delete obj;
    }
    check(spd::findClass("no.such.Class") == nullptr,
          "unknown name is null, never fatal, in findClass");
    check(spd::newInstance("no.such.Class") == nullptr,
          "newInstance of an unknown name is null");
    check(spd::findClass(nullptr) == nullptr, "null name is null");

    // Duplicate registration: first wins, loudly ignored, count unchanged.
    {
        size_t before = spd::registeredClassCount();
        check(!spd::registerClassWithFactory(
                  "com.testbundle.Hero",
                  []() -> spd::Bundlable* { return new Mob(); }),
              "duplicate registration returns false");
        checkEq((long long)spd::registeredClassCount(), (long long)before,
                "duplicate registration does not grow the registry");
        spd::Bundlable* obj = spd::newInstance("com.testbundle.Hero");
        check(obj && std::strcmp(obj->javaClassName(), "com.testbundle.Hero") == 0,
              "first registration wins on duplicates");
        delete obj;
    }
    check(!spd::registerClassWithFactory("", nullptr),
          "empty name refused");
    check(!spd::registerClassWithFactory(nullptr, nullptr),
          "null name refused");

    // ------------------------------------------------------------------
    // 2. Aliases: alias -> live name, resolved by findClass/getClass.
    //    Java: addAlias(WornKey.class, "...SkeletonKey") maps the OLD name
    //    onto the live one; the generated table carries the real pair.
    // ------------------------------------------------------------------
    spd::Bundle::clearAliasesForTest();
    spd::Bundle::addAlias("com.testbundle.Hero", "com.testbundle.OldHero");
    {
        spd::Class* live = spd::findClass("com.testbundle.Hero");
        check(live == spd::findClass("com.testbundle.OldHero"),
              "alias resolves onto the live registry entry");
        check(spd::newInstance("com.testbundle.OldHero") != nullptr,
              "newInstance honours the alias");
    }
    // The generated table's SkeletonKey -> WornKey alias must be restored by
    // any code that clears aliases; re-add like the game's startup does.
    spd::Bundle::addAlias(
        "com.shatteredpixel.shatteredpixeldungeon.items.keys.WornKey",
        "com.shatteredpixel.shatteredpixeldungeon.items.keys.SkeletonKey");
    check(spd::findClass(
              "com.shatteredpixel.shatteredpixeldungeon.items.keys.SkeletonKey") ==
              spd::findClass(
                  "com.shatteredpixel.shatteredpixeldungeon.items.keys.WornKey"),
          "generated SkeletonKey alias resolves to the WornKey entry");
    spd::Bundle::clearAliasesForTest();

    // ------------------------------------------------------------------
    // 3. Fresh registry state for the rest of the file: only the two
    //    fixtures registered above remain.
    // ------------------------------------------------------------------
    spd::clearClassRegistryForTest();
    spd::Bundle::clearAliasesForTest();
    {
        const bool hero = spd::registerClassWithFactory(
            "com.testbundle.Hero", []() -> spd::Bundlable* { return new Hero(); });
        const bool mob = spd::registerClassWithFactory(
            "com.testbundle.Mob", []() -> spd::Bundlable* { return new Mob(); });
        check(hero && mob, "fixture registration after clear");
        checkEq((long long)spd::registeredClassCount(), 2,
                "registry holds exactly the two fixtures");
    }

    // ------------------------------------------------------------------
    // 4. Deep copy / ownership
    // ------------------------------------------------------------------
    {
        spd::Bundle b1;
        b1.putInt("hp", 20);
        spd::Bundle b2 = b1;  // copy ctor: deep
        b2.putInt("hp", 99);
        checkEq(b1.getInt("hp"), 20, "copy ctor does not alias the tree");
        checkEq(b2.getInt("hp"), 99, "copied bundle is independently mutable");

        spd::Bundle b3;
        b3.putString("name", "a");
        b3 = b1;  // assignment: deep, self-safe
        checkEq(b3.getInt("hp"), 20, "assignment copies the tree");
        b3.putString("name", "b");
        check(!b1.contains("name"), "assignment does not alias either");

        spd::Bundle sub;
        sub.putInt("x", 1);
        b1.putBundle("sub", sub);
        sub.putInt("x", 2);  // mutating the source after putBundle
        checkEq(b1.getBundle("sub").getInt("x"), 1,
                "putBundle copies at put time (Java shares; we own)");
        spd::Bundle got = b1.getBundle("sub");
        got.putInt("x", 7);  // getBundle hands out a clone
        checkEq(b1.getBundle("sub").getInt("x"), 1,
                "getBundle result does not alias the parent tree");
    }

    // ------------------------------------------------------------------
    // 5. __className FIRST in putBundlable/putCollection
    // ------------------------------------------------------------------
    {
        Hero hero;
        hero.hp = 30;
        hero.name = "Shattered";
        spd::Bundle b;
        b.putBundlable("hero", &hero);
        spd::Bundle sub = b.getBundle("hero");
        check(sub.getKeys()[0] == "__className",
              "putBundlable writes __className as the first member");
        check(sub.getString("__className") == "com.testbundle.Hero",
              "__className carries the dotted Java name");

        Hero a;
        a.hp = 1;
        Mob m;
        m.dmg = 5;
        std::vector<spd::Bundlable*> list{&a, nullptr, &m};
        b.putCollection("list", list);
        std::vector<spd::Bundle> arr = b.getBundleArray("list");
        checkEq((long long)arr.size(), 2,
                "putCollection skips nulls (Java parity)");
        if (arr.size() == 2) {
            check(arr[0].getKeys()[0] == "__className" &&
                      arr[1].getKeys()[0] == "__className",
                  "every collection element has __className first");
        }
    }

    // ------------------------------------------------------------------
    // 6. isNull / contains / remove / getKeys
    // ------------------------------------------------------------------
    {
        spd::Bundle b;
        check(!b.isNull(), "a fresh Bundle wraps an object");
        spd::Bundle missing = b.getBundle("nope");
        check(missing.isNull(), "getBundle of a missing key is isNull");

        // JSON null members: contains() is false (org.json isNull(key) is
        // true for absent AND null), reads treat null as absent.
        spd::Bundle parsed;
        check(readText("{\"a\":null,\"b\":1,\"c\":true}", parsed),
              "read a text with a null member");
        check(!parsed.contains("a"), "contains(null member) is false");
        check(!parsed.contains("zz"), "contains(missing) is false");
        check(parsed.contains("b") && parsed.contains("c"),
              "contains(present) is true");
        checkEq(parsed.getInt("a"), 0, "null member reads as absent");
        check(parsed.remove("a"), "remove of a null-valued member succeeds");
        check(parsed.remove("b"), "remove of a live member succeeds");
        check(!parsed.remove("b"), "remove of a removed member fails");
        check(!parsed.contains("b"), "removed member is gone");

        // Insertion order + org.json's "overwrite keeps position".
        spd::Bundle o;
        o.putInt("b", 1);
        o.putInt("a", 2);
        o.putInt("c", 3);
        o.putInt("a", 4);  // overwrite: position preserved
        std::vector<std::string> keys = o.getKeys();
        check(keys.size() == 3 && keys[0] == "b" && keys[1] == "a" &&
                  keys[2] == "c",
              "getKeys is insertion order; overwrite keeps position");
    }

    // ------------------------------------------------------------------
    // 7. opt* semantics on a liberal input
    // ------------------------------------------------------------------
    {
        spd::Bundle b;
        check(readText("{\"i\":5,\"f\":1.5,\"s\":\"hi\",\"t\":true,"
                       "\"n42\":\"42\",\"n15\":\"1.5\",\"up\":\"TRUE\","
                       "\"obj\":{\"x\":9},\"arr\":[1,2]}", b),
              "read the opt-semantics fixture");

        checkEq(b.getInt("i"), 5, "getInt of an int");
        checkEq(b.getInt("f"), 1, "getInt of 1.5 truncates toward zero");
        checkEq(b.getInt("s"), 0, "getInt of a non-numeric string is 0");
        checkEq(b.getInt("n42"), 42, "getInt parses a numeric string");
        checkEq(b.getInt("n15"), 0, "getInt refuses \"1.5\" (parseInt rules)");
        checkEq(b.getInt("missing"), 0, "getInt of a missing key is 0");

        checkEq(b.getLong("i"), 5, "getLong of an int");
        checkEq(b.getLong("n42"), 42, "getLong parses a numeric string");

        const float half = b.getFloat("f");
        check(floatToBits(half) == floatToBits(1.5f), "getFloat of 1.5");
        check(floatToBits(b.getFloat("missing")) == 0, "getFloat of missing");

        check(b.getBoolean("t"), "getBoolean of true");
        check(b.getBoolean("up"), "getBoolean coerces the string TRUE");
        check(!b.getBoolean("s"), "getBoolean of a random string is false");
        check(!b.getBoolean("missing"), "getBoolean of missing is false");

        check(b.getString("s") == "hi", "getString of a string");
        check(b.getString("i") == "5", "getString coerces a number (optString)");
        check(b.getString("t") == "true", "getString coerces a bool");
        check(b.getString("obj") == "{\"x\":9}",
              "getString of an object is its JSON text (optString rule)");
        check(b.getString("missing").empty(), "getString of missing is empty");

        // getEnum: exact match, else index 0.
        static const char* const kStates[] = {"AWAKE", "ASLEEP", "CONFUSED"};
        spd::Bundle e;
        check(readText("{\"ok\":\"ASLEEP\",\"bad\":\"NOPE\",\"num\":7}", e),
              "read the enum fixture");
        checkEq(e.getEnum("ok", kStates, 3), 1, "getEnum exact match");
        checkEq(e.getEnum("bad", kStates, 3), 0, "getEnum unknown falls to 0");
        checkEq(e.getEnum("num", kStates, 3), 0,
                "getEnum of a non-string falls to 0");
        checkEq(e.getEnum("missing", kStates, 3), 0, "getEnum missing -> 0");
    }

    // ------------------------------------------------------------------
    // 8. Class / object reads and the "class " spelling asymmetry
    // ------------------------------------------------------------------
    {
        spd::Bundle b;
        spd::Class* hero = spd::findClass("com.testbundle.Hero");
        check(hero != nullptr, "Hero class resolvable");
        b.putClass("cls", hero);
        check(b.getString("cls") == "class com.testbundle.Hero",
              "putClass writes \"class <name>\" (Class.toString spelling)");
        check(b.getClass("cls") == hero, "getClass strips the prefix");
        b.putString("gone", "sentinel");
        b.putClass("gone", nullptr);  // Java: put(key, null Class) removes
        check(!b.contains("gone"), "putClass(null) removes the key");

        spd::Class* mob = spd::findClass("com.testbundle.Mob");
        const spd::Class* arrIn[2] = {hero, mob};
        b.putClassArray("clsArr", arrIn, 2);
        // BARE names: the asymmetry with putClass is Java's own.
        const spd::json::Value* raw = b.jsonValue()->get("clsArr");
        check(raw != nullptr && raw->isArray() && raw->length() == 2 &&
                  raw->at(0)->asString() == "com.testbundle.Hero" &&
                  raw->at(1)->asString() == "com.testbundle.Mob",
              "putClassArray writes bare names, no \"class \" prefix");
        std::vector<spd::Class*> back = b.getClassArray("clsArr");
        check(back.size() == 2 && back[0] == hero && back[1] == mob,
              "getClassArray round-trips");
        check(b.getClass("missing") == nullptr,
              "getClass of a missing key is null, not fatal");

        // get(): restores via the registry.
        spd::Bundle withHero;
        check(readText("{\"hero\":{\"__className\":\"com.testbundle.Hero\","
                       "\"hp\":11,\"name\":\"X\"}}", withHero),
              "read the hero fixture");
        spd::Bundlable* obj = withHero.get("hero");
        check(obj != nullptr, "get restores a registered class");
        if (obj) {
            Hero* h = static_cast<Hero*>(obj);  // registry says Hero
            checkEq(h->hp, 11, "restored object sees its fields");
            check(h->name == "X", "restored object sees its strings");
            delete obj;
        }
    }

    // ------------------------------------------------------------------
    // 9. Arrays: strict where Java is strict, empty-and-report where Java
    //    returned null.
    // ------------------------------------------------------------------
    {
        spd::Bundle b;
        const int ints[] = {3, 1, 2};
        const int64_t longs[] = {1LL << 40, -7};
        const float floats[] = {0.5f, 0.1f};
        const bool bools[] = {true, false, true};
        const std::string strs[2] = {"a<b", "quote\"slash\\"};
        b.putIntArray("nums", ints, 3);
        b.putLongArray("bigs", longs, 2);
        b.putFloatArray("rats", floats, 2);
        b.putBooleanArray("flags", bools, 3);
        b.putStringArray("strs", strs, 2);
        b.putIntArray("empty", static_cast<const int*>(nullptr), 0);

        std::vector<int> gotI = b.getIntArray("nums");
        check(gotI.size() == 3 && gotI[0] == 3 && gotI[1] == 1 && gotI[2] == 2,
              "int array round-trip");
        std::vector<int64_t> gotL = b.getLongArray("bigs");
        check(gotL.size() == 2 && gotL[0] == (1LL << 40) && gotL[1] == -7,
              "long array round-trip (64-bit values)");
        std::vector<float> gotF = b.getFloatArray("rats");
        check(gotF.size() == 2 && floatToBits(gotF[0]) == floatToBits(0.5f) &&
                  floatToBits(gotF[1]) == floatToBits(0.1f),
              "float array round-trip is bit-exact");
        std::vector<bool> gotB = b.getBooleanArray("flags");
        check(gotB.size() == 3 && gotB[0] && !gotB[1] && gotB[2],
              "bool array round-trip");
        std::vector<std::string> gotS = b.getStringArray("strs");
        check(gotS.size() == 2 && gotS[0] == "a<b" &&
                  gotS[1] == "quote\"slash\\",
              "string array round-trip keeps escapes decoded");
        check(b.getIntArray("empty").empty(), "empty int array round-trips");
        check(b.getIntArray("missing").empty(), "missing array -> empty");
        check(b.getIntArray("nums").size() == 3, "vector overload matches");

        // Strict element rules, mirrored from org.json.
        spd::Bundle mixed;
        check(readText("{\"badInt\":[1,\"x\"],\"libFloat\":[1.5,\"2.5\","
                       "true,7],\"badStr\":[1],\"badObj\":[1],\"nullInArr\":"
                       "[null,2]}", mixed),
              "read the strictness fixture");
        check(mixed.getIntArray("badInt").empty(),
              "one bad int element nullifies the array (Java: outer catch)");
        std::vector<float> lf = mixed.getFloatArray("libFloat");
        check(lf.size() == 4 && floatToBits(lf[0]) == floatToBits(1.5f) &&
                  floatToBits(lf[1]) == floatToBits(2.5f) &&
                  floatToBits(lf[2]) == 0 &&
                  floatToBits(lf[3]) == floatToBits(7.0f),
              "float array elements are optDouble (liberal)");
        check(mixed.getStringArray("badStr").empty(),
              "getStringArray is strict about elements");
        check(mixed.getBundleArray("badObj").empty(),
              "getBundleArray is strict about elements");
        std::vector<float> nf = mixed.getFloatArray("nullInArr");
        check(nf.size() == 2 && floatToBits(nf[0]) == 0 &&
                  floatToBits(nf[1]) == floatToBits(2.0f),
              "float array reads a null element as 0.0 (Java optDouble)");
    }

    // ------------------------------------------------------------------
    // 10. Collections: skip nulls/non-objects, fatal on bad class names is
    //     proven in test_bundle_fatal.cpp.
    // ------------------------------------------------------------------
    {
        spd::Bundle b;
        check(readText("{\"list\":[null,{\"__className\":\"com.testbundle."
                       "Hero\",\"hp\":1},{\"__className\":\"com.testbundle."
                       "Mob\",\"dmg\":2},\"junk\",true]}", b),
              "read the collection fixture");
        std::vector<spd::Bundlable*> coll = b.getCollection("list");
        checkEq((long long)coll.size(), 2,
                "collection skips nulls and non-objects");
        if (coll.size() == 2) {
            check(std::strcmp(coll[0]->javaClassName(), "com.testbundle.Hero") == 0 &&
                      std::strcmp(coll[1]->javaClassName(), "com.testbundle.Mob") == 0,
                  "collection restores the right classes in order");
            Hero* h = static_cast<Hero*>(coll[0]);
            Mob* m = static_cast<Mob*>(coll[1]);
            checkEq(h->hp, 1, "restored collection element fields (Hero)");
            checkEq(m->dmg, 2, "restored collection element fields (Mob)");
        }
        for (spd::Bundlable* o : coll) delete o;
        check(b.getCollection("missing").empty(), "missing collection is empty");
    }

    // ------------------------------------------------------------------
    // 11. Floats: bit-exact round-trip and org.json's non-finite rule
    // ------------------------------------------------------------------
    {
        spd::Bundle b;
        const float tricky[] = {0.1f, -0.0f, 1.4e-45f, 3.4e38f,
                                1.0f / 3.0f, 123456.789f, -2.5f};
        b.putFloatArray("tricky", tricky, 7);
        for (int i = 0; i < 7; ++i) {
            char key[8];
            std::snprintf(key, sizeof(key), "f%d", i);
            b.putFloat(key, tricky[i]);
        }
        std::vector<float> back = b.getFloatArray("tricky");
        check(back.size() == 7, "tricky float array length");
        for (int i = 0; i < 7; ++i) {
            bool same = floatToBits(back[i]) == floatToBits(tricky[i]);
            check(same, "tricky float array element survives bit-exactly");
        }
        for (int i = 0; i < 7; ++i) {
            char key[8];
            std::snprintf(key, sizeof(key), "f%d", i);
            bool same = floatToBits(b.getFloat(key)) == floatToBits(tricky[i]);
            check(same, "tricky float scalar survives bit-exactly");
        }
        // -0.0 must stay -0.0, not fold into +0.0.
        check(floatToBits(b.getFloat("f1")) == (int32_t)0x80000000,
              "negative zero keeps its sign bit");

        // Non-finite values are refused, org.json rule, and the old value
        // survives.
        const float nan = std::nanf("");
        const float inf = HUGE_VALF;
        b.putInt("keep", 5);
        b.putFloat("keep", nan);
        checkEq(b.getInt("keep"), 5, "putFloat(NaN) refuses and keeps the old value");
        b.putFloat("inf", inf);
        check(!b.contains("inf"), "putFloat(+inf) writes nothing");
        b.putFloat("ninf", -inf);
        check(!b.contains("ninf"), "putFloat(-inf) writes nothing");
        const float withNaN[] = {1.0f, 0.0f / 0.0f};
        b.putInt("keepArr", 9);
        b.putFloatArray("keepArr", withNaN, 2);
        checkEq(b.getInt("keepArr"), 9,
                "putFloatArray with NaN refuses the whole put");
    }

    // ------------------------------------------------------------------
    // 12. read/write: gzip default, plain option, top-level array wrapping,
    //     malformed input.
    // ------------------------------------------------------------------
    {
        spd::Bundle b;
        b.putInt("hp", 20);
        b.putString("name", "Shattered");
        Hero hero;
        hero.hp = 7;
        b.putBundlable("hero", &hero);
        std::vector<spd::Bundlable*> allies{&hero, nullptr};
        b.putCollection("allies", allies);

        std::string gz;
        check(b.write(gz), "write with the default (compressed=true)");
        check(spd::gzip::looksCompressed(gz.data(), gz.size()),
              "default write is gzip");

        spd::Bundle back;
        check(spd::Bundle::read(gz, back), "gzip round-trip reads");
        checkEq(back.getInt("hp"), 20, "gzip round-trip value");
        check(back.getString("name") == "Shattered", "gzip round-trip string");
        spd::Bundlable* restored = back.get("hero");
        check(restored != nullptr && std::strcmp(restored->javaClassName(),
                                                 "com.testbundle.Hero") == 0,
              "gzip round-trip restores objects");
        delete restored;

        std::string plain;
        check(b.write(plain, false), "write(compressed=false)");
        check(!spd::gzip::looksCompressed(plain.data(), plain.size()),
              "plain write is not gzip");
        check(plain == b.toString(), "plain write equals toString()");
        spd::Bundle back2;
        check(spd::Bundle::read(plain, back2), "plain text reads back");
        checkEq(back2.getInt("hp"), 20, "plain round-trip value");

        // Write->read->write stability: our own output re-reads byte-equal.
        std::string plain2;
        check(back2.write(plain2, false), "re-write the round-trip");
        check(plain == plain2, "write/parse/write is byte-stable");

        // Top-level array: wrapped under DEFAULT_KEY.
        spd::Bundle arrWrap;
        check(readText("[{\"__className\":\"com.testbundle.Mob\",\"dmg\":1},"
                       "{\"__className\":\"com.testbundle.Mob\",\"dmg\":2}]",
                       arrWrap),
              "read a top-level array");
        std::vector<spd::Bundle> items = arrWrap.getBundleArray();
        checkEq((long long)items.size(), 2,
                "top-level array lands under DEFAULT_KEY");
        checkEq(items[1].getInt("dmg"), 2, "wrapped array element fields");

        // Malformed input: false, never fatal. NOTE: trailing commas are NOT
        // listed here -- the frozen json.cpp parser accepts them by design
        // ("liberal reader", json.h), while org.json rejects them; that
        // accepted-superset divergence is documented in docs/SAVES.md.
        spd::Bundle sink;
        const char* bad[] = {"", "  ", "{", "{\"a\":}", "[1,2", "{}x",
                             "42", "\"just a string\"", "null", "tru"};
        for (const char* t : bad) {
            bool ok = readText(t, sink);
            if (ok) std::fprintf(stderr, "  read() ACCEPTED: '%s'\n", t);
            check(!ok, "malformed input rejected without aborting");
        }
        std::string bogus("\x1f\x8b" "JUNKJUNKJUNK", 15);
        check(!spd::Bundle::read(bogus, sink),
              "gzip magic with a corrupt stream is rejected");
    }

    // ------------------------------------------------------------------
    // 13. setJsonValue takes ownership; jsonValue exposes the tree.
    // ------------------------------------------------------------------
    {
        spd::json::Value* obj = spd::json::Value::makeObject();
        obj->putInt("k", 42);
        spd::Bundle b;
        b.setJsonValue(obj);  // takes ownership
        checkEq(b.getInt("k"), 42, "setJsonValue adopts the tree");
        check(b.jsonValue() == obj, "jsonValue returns the adopted tree");
        b.setJsonValue(nullptr);
        check(b.isNull(), "setJsonValue(null) makes an isNull bundle");
        // ~Bundle must not double-free: passing through dtor after replaces.
    }

    std::printf("\nbundle: %d checks, %d failures\n", g_checks, g_failures);
    if (g_failures == 0) {
        std::printf("bundle: all checks passed\n");
        return 0;
    }
    return 1;
}
