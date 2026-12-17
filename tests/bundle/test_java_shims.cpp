// Parity tests for the java_* shims in src/compat (the "shim audit").
//
// Every expectation here is Java's own behaviour, not the port's current
// behaviour: the shims exist to make the ported game code run exactly as it
// did on the JVM, so a divergence is a bug in the shim, never in the test.
//
// Sections:
//  1. Math: abs(Integer.MIN_VALUE) wraps, round() is floor(x+0.5) in the
//     ARGUMENT's precision with a saturating cast, min/max pick NaN and the
//     signed zero exactly like OpenJDK, floorMod/floorDiv keep the divisor's
//     sign and survive MIN_VALUE / -1.
//  2. JavaRandom: fixed sequences from the real JDK algorithm (the same
//     values the committed tests/random golden holds), including the
//     nextInt(bound) rejection path and nextLong's sign-extended low word.
//  3. String: indexOf/substring/split/trim/replace/equalsIgnoreCase/
//     hashCode against java.lang.String semantics.
//  4. Collections: ArrayList, LinkedList, ArrayDeque, HashMap, HashSet,
//     including the remove()-reindex paths.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "compat/java_deque.h"
#include "compat/java_linkedlist.h"
#include "compat/java_list.h"
#include "compat/java_map.h"
#include "compat/java_math.h"
#include "compat/java_random.h"
#include "compat/java_string.h"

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

uint32_t floatToBits(float f) {
    uint32_t bits;
    std::memcpy(&bits, &f, sizeof(bits));
    return bits;
}

uint64_t doubleToBits(double d) {
    uint64_t bits;
    std::memcpy(&bits, &d, sizeof(bits));
    return bits;
}

}  // namespace

int main() {
    // ------------------------------------------------------------------
    // 1. Math
    // ------------------------------------------------------------------
    {
        // abs: MIN_VALUE wraps onto itself, as in Java (no UB along the way).
        checkEq(spd::Math::abs(-5), 5, "abs(-5)");
        checkEq(spd::Math::abs(5), 5, "abs(5)");
        checkEq(spd::Math::abs(INT_MIN), INT_MIN,
                "abs(Integer.MIN_VALUE) stays MIN_VALUE (Java)");
        checkEq(spd::Math::abs((long)LONG_MIN), (long long)LONG_MIN,
                "abs(Long.MIN_VALUE) stays MIN_VALUE (Java)");

        // round(float) is (int)Math.floor(a + 0.5): ties go UP (toward +inf),
        // and the JVM performs the addition in DOUBLE even for the float
        // overload (verified against java.lang.Math).
        checkEq(spd::Math::round(0.5f), 1, "round(0.5f)");
        checkEq(spd::Math::round(-0.5f), 0, "round(-0.5f) != -1 (floor, not C round)");
        checkEq(spd::Math::round(1.5f), 2, "round(1.5f)");
        checkEq(spd::Math::round(-1.5f), -1, "round(-1.5f) ties toward +inf");
        checkEq(spd::Math::round(2.5f), 3, "round(2.5f)");
        checkEq(spd::Math::round(-2.5f), -2, "round(-2.5f)");
        // 0x3EFFFFFF: the float sum 0.49999997f + 0.5f rounds UP to 1.0f, but
        // the JVM's double sum stays below 1.0 -> 0. round(16777215f) pins the
        // same widening from the other side: the float sum is 16777216f, the
        // JVM answers 16777215.
        checkEq(spd::Math::round(0.49999997f), 0,
                "round(float) adds in double precision, like the JVM");
        checkEq(spd::Math::round(16777215.0f), 16777215,
                "round(float) adds in double precision, like the JVM");
        checkEq(spd::Math::round(1e30f), INT_MAX, "round(huge float) saturates");
        checkEq(spd::Math::round(-1e30f), INT_MIN, "round(-huge float) saturates");
        checkEq(spd::Math::round(std::nanf("")), 0, "round(NaN) is 0");

        // round(double) is (long)Math.floor(a + 0.5d), saturating at 2^63.
        checkEq(spd::Math::round(0.5), 1, "round(0.5)");
        checkEq(spd::Math::round(-0.5), 0, "round(-0.5)");
        checkEq(spd::Math::round(1e30), (long long)LONG_MAX,
                "round(huge double) saturates to Long.MAX");
        checkEq(spd::Math::round(-1e30), (long long)LONG_MIN,
                "round(-huge double) saturates to Long.MIN");

        // min/max: NaN wins; min always yields -0.0 and max always +0.0 for
        // mixed zeros, in either argument order (Javadoc + local JVM).
        const float nanf = std::nanf("");
        const double nand = std::nan("");
        check(std::isnan(spd::Math::min(nanf, 1.0f)), "min(NaN, 1) is NaN");
        check(std::isnan(spd::Math::max(1.0f, nanf)), "max(1, NaN) is NaN");
        check(std::isnan(spd::Math::min(1.0, nand)), "min(1, NaN) is NaN (double)");
        // OpenJDK's exact zero rules: min returns -0.0 and max +0.0 for every
        // mixed-zero case, regardless of which argument carries the sign.
        check(std::signbit(spd::Math::min(0.0f, -0.0f)),
              "min(+0.0, -0.0) is -0.0");
        check(std::signbit(spd::Math::min(-0.0f, 0.0f)),
              "min(-0.0, +0.0) is -0.0");
        check(!std::signbit(spd::Math::max(-0.0f, 0.0f)),
              "max(-0.0, +0.0) is +0.0");
        check(!std::signbit(spd::Math::max(0.0f, -0.0f)),
              "max(+0.0, -0.0) is +0.0");
        check(std::signbit(spd::Math::min(0.0, -0.0)),
              "min(+0.0, -0.0) is -0.0 (double)");
        check(std::signbit(spd::Math::min(-0.0, 0.0)),
              "min(-0.0, +0.0) is -0.0 (double)");
        check(!std::signbit(spd::Math::max(-0.0, 0.0)),
              "max(-0.0, +0.0) is +0.0 (double)");
        check(!std::signbit(spd::Math::max(0.0, -0.0)),
              "max(+0.0, -0.0) is +0.0 (double)");
        checkEq(spd::Math::min(3, 5), 3, "min(int)");
        checkEq(spd::Math::max(3, 5), 5, "max(int)");

        // floorMod/floorDiv: the result follows the DIVISOR's sign.
        checkEq(spd::Math::floorMod(-7, 3), 2, "floorMod(-7, 3)");
        checkEq(spd::Math::floorMod(7, -3), -2, "floorMod(7, -3)");
        checkEq(spd::Math::floorMod(-7, -3), -1, "floorMod(-7, -3)");
        checkEq(spd::Math::floorDiv(-7, 3), -3, "floorDiv(-7, 3)");
        checkEq(spd::Math::floorDiv(7, -3), -3, "floorDiv(7, -3)");
        checkEq(spd::Math::floorDiv(-7, -3), 2, "floorDiv(-7, -3)");
        // MIN_VALUE / -1 is the documented overflow: Java returns MIN_VALUE
        // and floorMod returns 0 (on x86 the raw idiv would raise SIGFPE).
        checkEq(spd::Math::floorDiv(INT_MIN, -1), INT_MIN,
                "floorDiv(MIN, -1) wraps like Java");
        checkEq(spd::Math::floorMod(INT_MIN, -1), 0,
                "floorMod(MIN, -1) is 0 like Java");

        // Java's float->int/long casts: truncate, NaN->0, saturate.
        checkEq(spd::Math::toInt(2.9), 2, "toInt truncates toward zero");
        checkEq(spd::Math::toInt(-2.9), -2, "toInt(-2.9)");
        checkEq(spd::Math::toInt(1e30), INT_MAX, "toInt saturates");
        checkEq(spd::Math::toInt(-1e30), INT_MIN, "toInt(-) saturates");
        checkEq(spd::Math::toInt(std::nan("")), 0, "toInt(NaN) is 0");
        checkEq(spd::Math::toLong(1e30), (long long)LONG_MAX, "toLong saturates");
        checkEq(spd::Math::toLong(-1e30), (long long)LONG_MIN,
                "toLong(-) saturates");
    }

    // ------------------------------------------------------------------
    // 2. JavaRandom: literal JDK outputs.
    // ------------------------------------------------------------------
    {
        using spd::compat::JavaRandom;

        JavaRandom r0(0LL);
        checkEq(r0.nextInt(), -1155484576, "seed 0 nextInt #1");
        checkEq(r0.nextInt(), -723955400, "seed 0 nextInt #2");
        checkEq(r0.nextInt(), 1033096058, "seed 0 nextInt #3");

        // Values from the committed Java golden (tests/random/golden.txt,
        // `nextLong 0 ...`): the low next(32) word is sign-extended before it
        // is added, so a negative low word SUBTRACTS.
        JavaRandom r0l(0LL);
        checkEq(r0l.nextLong(), -4962768465676381896LL, "seed 0 nextLong #1");
        checkEq(r0l.nextLong(), 4437113781045784766LL, "seed 0 nextLong #2");
        checkEq(r0l.nextLong(), -6688467811848818630LL, "seed 0 nextLong #3");

        JavaRandom r0b(0LL);
        check(r0b.nextBoolean() && r0b.nextBoolean() && !r0b.nextBoolean(),
              "seed 0 nextBoolean sequence 1,1,0");

        JavaRandom r0f(0LL);
        checkEq(floatToBits(r0f.nextFloat()), 1060839604, "seed 0 nextFloat bits #1");
        checkEq(floatToBits(r0f.nextFloat()), 1062525265, "seed 0 nextFloat bits #2");

        JavaRandom r0d(0LL);
        checkEq((long long)doubleToBits(r0d.nextDouble()), (long long)4604759192054975113ULL,
                "seed 0 nextDouble bits #1");

        JavaRandom r42(42LL);
        checkEq(r42.nextInt(), -1170105035, "seed 42 nextInt #1");
        JavaRandom r42l(42LL);
        checkEq(r42l.nextLong(), -5025562857975149833LL, "seed 42 nextLong #1");

        JavaRandom rm1(-1LL);
        checkEq(rm1.nextInt(), 1155099827, "seed -1 nextInt #1");

        // nextInt(bound): power-of-two fast path, plain modulo, and the
        // rejection loop (2^30+1 rejects often).
        JavaRandom b1000(0LL);
        const int want1000[] = {360, 948, 29, 447, 515, 53};
        for (int i = 0; i < 6; ++i)
            checkEq(b1000.nextInt(1000), want1000[i], "seed 0 nextInt(1000)");

        JavaRandom b1024(0LL);
        const int want1024[] = {748, 851, 246, 620, 652, 316};
        for (int i = 0; i < 6; ++i)
            checkEq(b1024.nextInt(1024), want1024[i], "seed 0 nextInt(1024) pow2");

        JavaRandom bOdd(0LL);
        const int wantOdd[] = {516548029, 663681053, 251269761, 715581077};
        for (int i = 0; i < 4; ++i)
            checkEq(bOdd.nextInt(1073741825), wantOdd[i],
                    "seed 0 nextInt(2^30+1) rejection path");

        JavaRandom b42(42LL);
        const int want42[] = {130, 763, 248, 884, 970, 525};
        for (int i = 0; i < 6; ++i)
            checkEq(b42.nextInt(1000), want42[i], "seed 42 nextInt(1000)");

        // setSeed is the same xor-and-mask as construction.
        JavaRandom reseeded(999LL);
        reseeded.setSeed(0LL);
        checkEq(reseeded.nextInt(), -1155484576,
                "setSeed(0) matches seeded construction");
    }

    // ------------------------------------------------------------------
    // 3. String
    // ------------------------------------------------------------------
    {
        using spd::String;

        checkEq(String("abc").length(), 3, "length(abc)");
        checkEq(String("caf\xC3\xA9").length(), 4,
                "length counts code points (cafe-acute is one)");
        checkEq((long long)String("caf\xC3\xA9").charAt(3), 0xE9,
                "charAt decodes a 2-byte code point");
        check(String("abc").charAt(2) == 'c', "charAt(2) of abc");

        check(String("abcdef").substring(2).equals("cdef"), "substring(2)");
        check(String("abcdef").substring(1, 3).equals("bc"), "substring(1,3)");
        check(String("abcdef").substring(3, 3).isEmpty(), "substring(3,3) empty");

        checkEq(String("hello").indexOf('l'), 2, "indexOf(char)");
        checkEq(String("hello").indexOf('l', 3), 3, "indexOf(char, from)");
        checkEq(String("hello").indexOf(String("ll")), 2, "indexOf(String)");
        checkEq(String("hello").indexOf(String("")), 0, "indexOf(empty) is 0");
        checkEq(String("hello").indexOf(String(""), 3), 3, "indexOf(empty, 3)");
        checkEq(String("hello").indexOf(String(""), 99), 5,
                "indexOf(empty, past end) is length");
        checkEq(String("hello").indexOf(String("z")), -1, "indexOf(absent)");
        checkEq(String("hello").lastIndexOf('l'), 3, "lastIndexOf(char)");
        checkEq(String("hello").lastIndexOf(String("l")), 3, "lastIndexOf(String)");

        check(String("hello").startsWith("he"), "startsWith");
        check(!String("hello").startsWith("he!"), "startsWith false");
        check(String("hello").endsWith("lo"), "endsWith");
        check(String("hello").endsWith(""), "endsWith empty");

        check(String("  a b \t").trim().equals("a b"), "trim");
        check(String("").trim().isEmpty(), "trim of empty");
        check(String("HeLLo").equalsIgnoreCase("hello"), "equalsIgnoreCase");
        check(!String("hello").equalsIgnoreCase("hell"), "equalsIgnoreCase len");

        check(String("banana").replace('a', 'o').equals("bonono"),
              "replace(char) replaces all");
        check(String("banana").replace(String("an"), String("AN")).equals("bANANa"),
              "replace(String) replaces all");
        check(String("abc").replace(String(""), String("x")).equals("abc"),
              "replace(empty) is a no-op");

        // split: JDK bookkeeping (limit 0 strips trailing empties, negative
        // keeps them, positive caps the array).
        checkEq((long long)String("a,b,,c").split(",").size(), 4, "split keeps inner empty");
        checkEq((long long)String("a,b,,").split(",").size(), 2, "split strips trailing empties");
        checkEq((long long)String("a,b,,").split(",", -1).size(), 4, "split(-1) keeps trailing");
        checkEq((long long)String("a,b,c").split(",", 2).size(), 2, "split limit caps");
        check(String("a,b,c").split(",", 2)[1].equals("b,c"),
              "split limit keeps the remainder intact");
        checkEq((long long)String("").split(",").size(), 1, "split of empty is [\"\"]");
        check(String("x\n\ny").split("\n\n")[1].equals("y"),
              "split on a two-char separator");

        checkEq(String("abc").hashCode(), 96354, "String.hashCode(abc)");
        checkEq(String("").hashCode(), 0, "String.hashCode(empty)");
    }

    // ------------------------------------------------------------------
    // 4. Collections
    // ------------------------------------------------------------------
    {
        // ArrayList
        spd::ArrayList<int> list;
        list.add(1);
        list.add(2);
        list.add(3);
        checkEq(list.size(), 3, "ArrayList size");
        checkEq(list.get(1), 2, "ArrayList get");
        checkEq(list.set(1, 9), 2, "ArrayList set returns the old element");
        checkEq(list.get(1), 9, "ArrayList set stored the new element");
        checkEq(list.remove(0), 1, "ArrayList remove(index) returns the element");
        checkEq(list.indexOf(9), 0, "ArrayList indexOf after remove");
        check(list.contains(3), "ArrayList contains");
        // remove(Object) is SFINAE-disabled for integral T -- remove(3) would
        // be the INDEX overload, exactly the Java ArrayList<Integer> hazard.
        // Exercise the object form on a non-integral element type.
        spd::ArrayList<spd::String> names;
        names.add("a");
        names.add("b");
        names.add("c");
        check(names.remove(spd::String("b")), "ArrayList remove(Object)");
        check(!names.remove(spd::String("zz")), "ArrayList remove(absent Object)");
        check(names.get(0).equals("a") && names.get(1).equals("c"),
              "ArrayList remove(Object) shifts left");
        // list is [9, 3] here
        list.add(5);
        list.add(4);
        list.sort();
        check(list.get(0) == 3 && list.get(1) == 4 && list.get(2) == 5 &&
                  list.get(3) == 9,
              "ArrayList sort");
        spd::ArrayList<int> sub = list.subList(1, 3);
        check(sub.size() == 2 && sub.get(0) == 4 && sub.get(1) == 5,
              "ArrayList subList");

        // LinkedList doubles as Deque
        spd::LinkedList<int> ll;
        ll.addFirst(2);
        ll.addFirst(1);
        ll.addLast(3);
        checkEq(ll.getFirst(), 1, "LinkedList getFirst");
        checkEq(ll.getLast(), 3, "LinkedList getLast");
        checkEq(ll.removeFirst(), 1, "LinkedList removeFirst");
        checkEq(ll.removeLast(), 3, "LinkedList removeLast");
        checkEq(ll.size(), 1, "LinkedList size after deque ops");
        checkEq(ll.pollFirst(), 2, "LinkedList pollFirst");
        checkEq(ll.pollFirst(), 0, "LinkedList pollFirst on empty is default");
        ll.add(7);
        ll.add(8);
        checkEq(ll.remove(0), 7, "LinkedList remove(index)");
        checkEq(ll.get(0), 8, "LinkedList remove shifts left");
        spd::LinkedList<spd::String> lls;
        lls.add("x");
        lls.add("y");
        check(lls.remove(spd::String("x")), "LinkedList remove(Object)");
        check(lls.get(0).equals("y"),
              "LinkedList remove(Object) shifts left");

        // ArrayDeque: stack + queue ends
        spd::ArrayDeque<int> dq;
        dq.push(1);
        dq.push(2);
        checkEq(dq.pop(), 2, "ArrayDeque push/pop is LIFO");
        dq.addLast(3);
        checkEq(dq.removeLast(), 3, "ArrayDeque addLast/removeLast");
        dq.addFirst(4);
        checkEq(dq.peekFirst(), 4, "ArrayDeque peekFirst");
        checkEq(dq.peekLast(), 1, "ArrayDeque peekLast");
        int out = 0;
        check(dq.pollFirst(out) && out == 4, "ArrayDeque pollFirst");
        check(dq.pollLast(out) && out == 1, "ArrayDeque pollLast");
        spd::ArrayDeque<int> emptyDq;
        checkEq(emptyDq.peek(), 0, "ArrayDeque peek on empty is default");
        check(!emptyDq.pollFirst(out), "ArrayDeque pollFirst on empty is false");

        // HashMap: overwrite keeps position; remove reindexes the tail.
        spd::HashMap<spd::String, int> map;
        map.put("a", 1);
        map.put("b", 2);
        map.put("c", 3);
        map.put("d", 4);
        check(map.put("b", 20), "HashMap put reports a replacement");
        checkEq(map.get("b"), 20, "HashMap overwrite value");
        check(map.remove("b"), "HashMap remove");
        checkEq(map.get("c"), 3, "HashMap get after reindex (c)");
        checkEq(map.get("d"), 4, "HashMap get after reindex (d)");
        check(!map.containsKey("b"), "HashMap removed key is gone");
        spd::ArrayList<spd::String> keys = map.keySet();
        checkEq((long long)keys.size(), 3, "HashMap keySet size");
        check(keys.get(0).equals("a") && keys.get(1).equals("c") &&
                  keys.get(2).equals("d"),
              "HashMap iterates insertion order");
        checkEq(map.get("zz"), 0, "HashMap get(absent) is the default value");

        // HashSet
        spd::HashSet<int> set;
        check(set.add(5), "HashSet add");
        check(!set.add(5), "HashSet add duplicate is false");
        set.add(6);
        set.add(7);
        check(set.remove(6), "HashSet remove");
        check(!set.contains(6), "HashSet removed element is gone");
        check(set.contains(7), "HashSet later element survives reindex");
        checkEq(set.size(), 2, "HashSet size");
    }

    std::printf("\njava_shims: %d checks, %d failures\n", g_checks, g_failures);
    if (g_failures == 0) {
        std::printf("java_shims: all checks passed\n");
        return 0;
    }
    return 1;
}
