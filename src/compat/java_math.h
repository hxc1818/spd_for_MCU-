// SPD C++17 port -- java.lang.Math / java.lang.Float / java.lang.Integer /
// java.lang.Long / java.lang.Character / java.util.Arrays / java.util.Collections
// / java.util.Random-free numeric helpers.
//
// The single most important note in this file: **no fast-math, ever**. The JPJ
// rules cannot be satisfied if the compiler may reassociate float arithmetic,
// assume NaN/Inf absent, or contract a*b+c into fma. The build must not pass
// -ffast-math / -Ofast, and this file must not use any intrinsic that changes
// rounding. Everything below calls the libm function directly and rounds
// exactly the way Java does.
//
// Java semantics implemented here that plain C++ gets wrong:
//   - `%` on negative operands: the result takes the *dividend's* sign, so
//     -7 % 3 == -1 in both languages, but our own mod() helper is provided
//     because the C++ `%` on a negative divisor (-7 % -3 == -1) differs from
//     Python-style corrected modulo, which some of the game's authors assume.
//   - Math.round(float/double) is floor(x + 0.5): -1.5 rounds to -1, not -2.
//     (C's round() rounds half away from zero, which is WRONG here.)
//   - Casting a float to int truncates toward zero and saturates nowhere --
//     Java clamps to Integer.MAX_VALUE on overflow; a direct C cast is UB, so
//     always go through spd::toInt()/toLong() below.
//   - Math.abs(int) of Integer.MIN_VALUE is Integer.MIN_VALUE in Java (it
//     overflows silently); we do the same rather than asserting.
#pragma once

#include "compat.h"
// This header uses String and ArrayList in its declarations, so it must pull in
// their definitions itself: it used to compile only when the includer happened
// to include java_string.h/java_list.h first.
#include "java_list.h"
#include "java_string.h"

#include <cmath>
#include <cfloat>
#include <climits>
#include <limits>

namespace spd {

// ===========================================================================
// java.lang.Math
// ===========================================================================
namespace Math {

constexpr double PI = 3.14159265358979323846;
constexpr double E  = 2.7182818284590452354;

// --- int/long -----------------------------------------------
inline int   min(int a, int b) { return a < b ? a : b; }
inline long  min(long a, long b) { return a < b ? a : b; }
inline long  min(long a, int b) { return a < static_cast<long>(b) ? a : static_cast<long>(b); }
inline long  min(int a, long b) { return static_cast<long>(a) < b ? static_cast<long>(a) : b; }
inline int   max(int a, int b) { return a > b ? a : b; }
inline long  max(long a, long b) { return a > b ? a : b; }
inline long  max(long a, int b) { return a > static_cast<long>(b) ? a : static_cast<long>(b); }
inline long  max(int a, long b) { return static_cast<long>(a) > b ? static_cast<long>(a) : b; }

// Java's Math.min/max(float|double) are NOT a plain comparison: a NaN
// argument wins (the result is NaN), and the signed zero follows the JDK's
// documented rule -- min(-0.0, +0.0) is -0.0 and max(-0.0, +0.0) is +0.0, in
// EITHER argument order (verified against java.lang.Math on the local JVM:
// both min orders return the -0.0 bits, both max orders the +0.0 bits).
// std::signbit is the floatToRawIntBits test.
inline float min(float a, float b) {
    if (a != a) return a;  // NaN
    if (a == 0.0f && b == 0.0f) return std::signbit(a) ? a : b;  // prefer -0
    return a < b ? a : b;
}
inline double min(double a, double b) {
    if (a != a) return a;
    if (a == 0.0 && b == 0.0) return std::signbit(a) ? a : b;
    return a < b ? a : b;
}
inline float max(float a, float b) {
    if (a != a) return a;
    if (a == 0.0f && b == 0.0f) return std::signbit(a) ? b : a;  // prefer +0
    return a >= b ? a : b;
}
inline double max(double a, double b) {
    if (a != a) return a;
    if (a == 0.0 && b == 0.0) return std::signbit(a) ? b : a;
    return a >= b ? a : b;
}

// Java: Math.abs(Integer.MIN_VALUE) == Integer.MIN_VALUE (the negation wraps).
// `-a` on MIN_VALUE is signed-overflow UB in C++, so negate in unsigned.
inline int  abs(int a)  { return a >= 0 ? a : static_cast<int>(0u - static_cast<unsigned>(a)); }
inline long abs(long a) { return a >= 0 ? a : static_cast<long>(0ull - static_cast<unsigned long long>(a)); }
inline float  abs(float a)  { return std::fabs(a); }
inline double abs(double a) { return std::fabs(a); }

// Java's floorMod / floorDiv (result has the divisor's sign).
//
// The guards mirror the JDK's documented exceptions and overflow instead of
// letting C++ hit UB:
//   * y == 0            -- Java throws ArithmeticException; we abort with it.
//   * x == MIN, y == -1 -- x / -1 and x % -1 overflow; Java's floorDiv wraps to
//                          MIN_VALUE and floorMod returns 0. x86 idiv would
//                          raise SIGFPE, so this case must be handled first.
inline int  floorMod(int x, int y) {
    if (y == 0) throwJavaException("ArithmeticException", "floorMod(%d, 0)", x);
    if (y == -1) return 0;
    int r = x % y;
    return (r != 0 && ((r ^ y) < 0)) ? r + y : r;
}
inline long floorMod(long x, long y) {
    if (y == 0) throwJavaException("ArithmeticException", "floorMod(%ld, 0)", x);
    if (y == -1) return 0;
    long r = x % y;
    return (r != 0 && ((r ^ y) < 0)) ? r + y : r;
}
inline int  floorDiv(int x, int y) {
    if (y == 0) throwJavaException("ArithmeticException", "floorDiv(%d, 0)", x);
    if (y == -1) return static_cast<int>(0u - static_cast<unsigned>(x));
    int q = x / y;
    return (x % y != 0 && ((x ^ y) < 0)) ? q - 1 : q;
}

// Java's integer remainder: same as C++ for exact types, provided for symmetry.
inline int  remainder(int x, int y)  { return x % y; }

// --- Java-mandated float->int truncation --------------------------------
// Java: (int)f truncates toward zero and saturates to MIN/MAX on overflow,
// and NaN -> 0. A plain C cast is UB outside the representable range, so every
// ported `(int)` cast on a float must go through here.
inline int toInt(float f) {
    if (std::isnan(f)) return 0;
    if (f >= 2147483647.0f) return INT_MAX;
    if (f <= -2147483648.0f) return INT_MIN;
    return static_cast<int>(f);
}
inline int toInt(double f) {
    if (std::isnan(f)) return 0;
    if (f >= 2147483647.0) return INT_MAX;
    if (f <= -2147483648.0) return INT_MIN;
    return static_cast<int>(f);
}
inline long toLong(double f) {
    if (std::isnan(f)) return 0;
    if (f >= 9223372036854775807.0) return std::numeric_limits<long>::max();
    if (f <= -9223372036854775808.0) return std::numeric_limits<long>::min();
    return static_cast<long>(f);
}

// --- rounding / truncation -----------------------------------------------
inline double floor(double a) { return std::floor(a); }
inline double ceil(double a)  { return std::ceil(a); }
inline float  floor(float a)  { return std::floor(a); }
inline float  ceil(float a)   { return std::ceil(a); }

// Math.round: floor(x + 0.5). NOT C's round().
// The JVM computes the float overload in DOUBLE precision even though the
// Javadoc spells it (int)Math.floor(a + 0.5f): verified against
// java.lang.Math on the local JVM, round(0.49999997f) is 0 (the float sum
// would round up to 1.0f) and round(16777215f) is 16777215 (the float sum
// would be 16777216f). So widen first. The cast then saturates like Java's,
// via toInt/toLong above.
inline int    round(float a)  { return toInt(std::floor(static_cast<double>(a) + 0.5)); }
inline long   round(double a) { return toLong(std::floor(a + 0.5)); }

inline double rint(double a) { return std::nearbyint(a); }   // round-half-even
// NOTE: Math.random() is deliberately absent -- it would need java.util.Random,
// which the random worker owns. Port `Math.random()` call sites to Random::Float().

// --- powers / roots / trig ----------------------------------------------
inline double sqrt(double a) { return std::sqrt(a); }
inline float  sqrt(float a)  { return std::sqrt(a); }
inline double cbrt(double a)  { return std::cbrt(a); }
inline double pow(double a, double b) { return std::pow(a, b); }
inline float  pow(float a, float b)   { return std::pow(a, b); }
inline double exp(double a)   { return std::exp(a); }
inline double log(double a)   { return std::log(a); }
inline double log10(double a) { return std::log10(a); }
inline double sin(double a)   { return std::sin(a); }
inline double cos(double a)   { return std::cos(a); }
inline double tan(double a)   { return std::tan(a); }
inline double asin(double a)  { return std::asin(a); }
inline double acos(double a)  { return std::acos(a); }
inline double atan(double a)  { return std::atan(a); }
inline double atan2(double y, double x) { return std::atan2(y, x); }
inline double hypot(double a, double b) { return std::hypot(a, b); }
inline double toRadians(double deg) { return deg * (PI / 180.0); }
inline double toDegrees(double rad) { return rad * (180.0 / PI); }

// Math.signum returns a float/double in Java; the game casts it to int.
inline double signum(double a) { return a > 0 ? 1.0 : (a < 0 ? -1.0 : a); }
inline float  signum(float a)  { return a > 0 ? 1.0f : (a < 0 ? -1.0f : a); }

} // namespace Math

// ===========================================================================
// java.lang.Integer / Long / Float  (constants and conversions)
// ===========================================================================
struct Integer {
    static constexpr int MAX_VALUE = INT_MAX;
    static constexpr int MIN_VALUE = INT_MIN;
    static constexpr int SIZE = 32;
    static constexpr int BYTES = 4;

    static String toString(int v);
    static String toHexString(int v);
    static int parseInt(const String& s);            // throws NumberFormatException
    static int parseInt(const String& s, int radix);
    static Integer valueOf(int v) { return Integer{v}; }
    static int compare(int a, int b) { return a < b ? -1 : (a == b ? 0 : 1); }

    int value = 0;
    int intValue() const { return value; }
};

struct Long {
    static constexpr long MAX_VALUE = LONG_MAX;
    static constexpr long MIN_VALUE = LONG_MIN;
    static constexpr int SIZE = 64;

    static String toString(long v);
    static long parseLong(const String& s);           // throws NumberFormatException
    static long parseLong(const String& s, int radix);
    static Long valueOf(long v) { return Long{v}; }
    static int compare(long a, long b) { return a < b ? -1 : (a == b ? 0 : 1); }

    long value = 0;
    long longValue() const { return value; }
};

struct Float {
    static constexpr float MAX_VALUE = FLT_MAX;
    static constexpr float MIN_VALUE = FLT_MIN;      // Java: smallest POSITIVE normal
    static constexpr float NaN = std::numeric_limits<float>::quiet_NaN();
    static constexpr float POSITIVE_INFINITY = std::numeric_limits<float>::infinity();
    static constexpr float NEGATIVE_INFINITY = -std::numeric_limits<float>::infinity();
    static constexpr float EPSILON = FLT_EPSILON;
    static constexpr int SIZE = 32;

    static String toString(float v);
    static float parseFloat(const String& s);
    static bool isNaN(float v) { return std::isnan(v); }
    static bool isInfinite(float v) { return std::isinf(v); }
    // Java's Float.compare total order: -0.0 < 0.0, NaN == NaN and > everything.
    static int compare(float a, float b);

    float value = 0;
    float floatValue() const { return value; }
};

struct Double {
    static constexpr double NaN = std::numeric_limits<double>::quiet_NaN();
    static constexpr double POSITIVE_INFINITY = std::numeric_limits<double>::infinity();
    static String toString(double v);
    static double parseDouble(const String& s);
    static bool isNaN(double v) { return std::isnan(v); }
    static int compare(double a, double b);
};

// ===========================================================================
// java.lang.Character (only the two calls the tree makes)
// ===========================================================================
struct Character {
    // Java's isWhitespace: space, \t \n \x0B \f \r \x1C-\x1F, and Unicode
    // space separators. We cover ASCII exactly plus the C1 separators; the
    // single call site filters Arabic text, which never contains them.
    static bool isWhitespace(jchar c);
    static bool isDigit(jchar c) { return c >= '0' && c <= '9'; }
    static bool isLetter(jchar c);
    static int digit(jchar c, int radix);
    static jchar toLowerCase(jchar c);
    static jchar toUpperCase(jchar c);
};

// ===========================================================================
// java.util.Arrays (the three helpers the tree uses)
// ===========================================================================
struct Arrays {
    // Arrays.asList(...) / Arrays.asList(array) -> an ArrayList.
    template <class T>
    static ArrayList<T> asList(std::initializer_list<T> init) { return ArrayList<T>(init); }

    template <class T>
    static ArrayList<T> asList(const std::vector<T>& v) { return ArrayList<T>(v.begin(), v.end()); }

    // Arrays.fill(array, value) for std::vector and for raw buffers.
    template <class T>
    static void fill(std::vector<T>& v, const T& value) { std::fill(v.begin(), v.end(), value); }

    template <class T>
    static void fill(T* p, size_t n, const T& value) { for (size_t i = 0; i < n; ++i) p[i] = value; }

    // Arrays.copyOf -> a new vector of exactly newLength, zero/default filled.
    template <class T>
    static std::vector<T> copyOf(const std::vector<T>& v, size_t newLength) {
        std::vector<T> out(newLength);
        size_t n = v.size() < newLength ? v.size() : newLength;
        for (size_t i = 0; i < n; ++i) out[i] = v[i];
        return out;
    }
};

// ===========================================================================
// java.util.Collections (sort / shuffle / reverse / unmodifiable / singleton)
// ===========================================================================
struct Collections {
    template <class T>
    static void sort(ArrayList<T>& l) { l.sort(); }

    template <class T, class Cmp>
    static void sort(ArrayList<T>& l, Cmp cmp) { l.sort(cmp); }

    template <class T>
    static void reverse(ArrayList<T>& l) { std::reverse(l.vec().begin(), l.vec().end()); }

    // Fisher-Yates, driven by a callback so this header does not depend on the
    // random layer (rand worker owns java.util.Random). The callback returns an
    // int in [0, bound). C++ call sites pass Random::Int bound-lambda.
    template <class T, class RandInt>
    static void shuffle(ArrayList<T>& l, RandInt randInt) {
        auto& v = l.vec();
        for (int i = static_cast<int>(v.size()) - 1; i > 0; --i) {
            int j = randInt(i + 1);
            std::swap(v[static_cast<size_t>(i)], v[static_cast<size_t>(j)]);
        }
    }

    // Collections.unmodifiableList/Set/Map: in a value-owning port there is no
    // wrapper object; the contract is enforced by handing back a copy.
    template <class T>
    static ArrayList<T> unmodifiable(const ArrayList<T>& l) { return l; }

    template <class T>
    static ArrayList<T> singleton(const T& e) { return ArrayList<T>{e}; }

    template <class T>
    static void addAll(ArrayList<T>& l, std::initializer_list<T> init) { for (const T& e : init) l.add(e); }
};

// ===========================================================================
// java.util.Objects (only equals/hashCode/requireNonNull are used)
// ===========================================================================
struct Objects {
    static bool isNull(const void* p) { return p == nullptr; }
    template <class T> static bool equals(const T& a, const T& b) { return a == b; }
    static int hashCode(const String& s) { return s.hashCode(); }
    template <class T> static int hashCode(const Ref<T>& p) { return identityHashCode(p.get()); }
    static String toString(const String& s) { return s; }
    static String toString(const char* s) { return String(s ? s : "null"); }
};

// Java's corrected modulo, for the places the port needs Python-style mod.
inline int mod(int x, int y) { int r = x % y; return (r < 0) != (y < 0) && r != 0 ? r + y : r; }

} // namespace spd
