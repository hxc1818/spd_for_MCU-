// SPD C++17 port -- printf-style formatting, java.lang.String.format subset.
//
// Verbs actually used by the game (grepped): %02d, %d, %s, %c, plus %f with
// precision in a few places -- and the committed bundles add the explicit
// argument-index form (%1$d, %2$.0f, ...; actors.hero.abilities.cleric.
// trinity, windows.wndtradeitem.steal, ...). Supported here, per the Java
// Formatter grammar:
//   conversions : d i u x X o c s S f e E g G b B %
//                 ('i'/'u' are C-isms kept for ported call sites only; real
//                  Java throws UnknownFormatConversionException for them)
//   flags       : - 0 + space # , (grouping is Java's locale form: groups of
//                 3, always -- see the LOCALE note below)
//   width, precision, and the argument index n$ (1-based). The explicit and
//   ordinary counters are INDEPENDENT, as in Java: "%2$s %s" with
//   (a, b, c) formats "b a".
// Java semantics that differ from C and are honoured here:
//   - %s on a null reference prints "null";
//   - %b prints "true"/"false" (never "1"/"0"); a null REFERENCE is "false"
//     in Java, but this port has no null-argument kind (a null const char*
//     is the STRING "null", so %b prints "true") -- a documented deviation;
//   - %x/%o/%u of a negative int/long print the two's-complement value at the
//     argument's own bit width (Java widens to unsigned for those
//     conversions): %x of -1 is "ffffffff" for an int arg and
//     "ffffffffffffffff" for a long long;
//   - %d/%x/%o/%u of a char argument is a fatal conversion error, exactly as
//     Java throws IllegalFormatConversionException (C printf would print a
//     numeric code);
//   - %f/%e/%g (and %s of a float/double) work from Java's SHORTEST decimal
//     digits of the value, rounded HALF_UP at the precision -- not the exact
//     binary expansion (that is DecimalFormat's convention; see the 0.615
//     divergence pinned in tests/messages);
//   - a float and a double with the same bits format differently ("%s" of
//     1.1f is "1.1", of (double) 1.1f is "1.100000023841858"), so FormatArg
//     tags FLOATING args with their binary width.
// LOCALE: Java's format is locale-sensitive, but the game only ever runs it
// under Locale.ENGLISH (Messages.java forces English for Arabic too), so
// this engine is fixed to English/ROOT: '.' decimal point, ',' grouping,
// 0-9 digits.
// Anything unsupported throws (fatal) rather than printing something wrong.
#pragma once

#include "java_string.h"

#include <vector>

namespace spd {

struct FormatArg {
    enum Kind { INTEGRAL, FLOATING, CHAR, STRING, BOOLEAN } kind = INTEGRAL;
    long long i = 0;
    double d = 0;
    jchar c = 0;
    String s;
    bool b = false;
    // Java picks formatting rules by the ARGUMENT'S TYPE, not the verb:
    //   INTEGRAL -> two's-complement bit width (32: int and everything
    //               narrower, so %x of a negative prints 8 hex digits;
    //               64: long long), used by %x/%o/%u;
    //   FLOATING -> 32 for float, 64 for double (%s of 1.1f is "1.1", of
    //               (double) 1.1f is "1.100000023841858").
    // Other kinds ignore it. 0 is never a valid tag; the engine checks.
    uint8_t width = 0;

    FormatArg() = default;
    FormatArg(const String& v) : kind(STRING), s(v) {}
    FormatArg(const char* v) : kind(STRING), s(v ? v : "null") {}
    FormatArg(bool v) : kind(BOOLEAN), b(v) {}
    FormatArg(char v) : kind(CHAR), c(static_cast<jchar>(static_cast<unsigned char>(v))) {}
    FormatArg(jchar v) : kind(CHAR), c(v) {}
    FormatArg(signed char v) : kind(INTEGRAL), i(v), width(32) {}
    FormatArg(unsigned char v) : kind(INTEGRAL), i(v), width(32) {}
    FormatArg(short v) : kind(INTEGRAL), i(v), width(32) {}
    FormatArg(unsigned short v) : kind(INTEGRAL), i(v), width(32) {}
    FormatArg(int v) : kind(INTEGRAL), i(v), width(32) {}
    FormatArg(unsigned int v) : kind(INTEGRAL), i(v), width(32) {}
    FormatArg(long v)
        : kind(INTEGRAL), i(v),
          width(static_cast<uint8_t>(sizeof(long) * 8)) {}
    FormatArg(unsigned long v)
        : kind(INTEGRAL), i(static_cast<long long>(v)),
          width(static_cast<uint8_t>(sizeof(long) * 8)) {}
    FormatArg(long long v) : kind(INTEGRAL), i(v), width(64) {}
    FormatArg(unsigned long long v)
        : kind(INTEGRAL), i(static_cast<long long>(v)), width(64) {}
    FormatArg(float v) : kind(FLOATING), d(v), width(32) {}
    FormatArg(double v) : kind(FLOATING), d(v), width(64) {}
};

// Engine. Throws (fatally) on a malformed or unsupported format string, and
// on a conversion whose argument kind Java would reject (IllegalFormat-
// ConversionException, MissingFormatArgumentException).
String formatArgs(const String& fmt, const FormatArg* args, size_t count);

// java.text.DecimalFormat subset used by the game's own decimalFormat()
// (Messages.java; the tree's patterns are "#", "#.##", "#.##x"). NOT the
// same convention as the %f above: DecimalFormat rounds the EXACT binary
// value HALF_EVEN, while %f rounds the shortest digits HALF_UP -- 0.615
// with "#.##" is "0.61" but "%.2f" is "0.62", and tests/messages pins that
// divergence as intentional. Always prints at least one integer digit
// ("0.5", never ".5"), never truncates integer digits (1234.56 with "#"
// is "1235"), strips fraction zeros down to the pattern's minimum, and
// appends a literal pattern suffix (the "x" in "#.##x"). decimalSeparator
// is the per-language symbol (Languages::decimalSeparator) in place of '.'.
String decimalFormat(const String& pattern, double value,
                     jchar decimalSeparator);

// Java primitive toString, exposed because %s of a float/double IS
// Double.toString/Float.toString (and the golden battery pins them
// separately). Integer.toHexString is the unsigned 32-bit hex form.
String javaDoubleToString(double v);
String javaFloatToString(float v);
String javaIntegerToHexString(int32_t v);

template <class... A>
inline String formatImpl(const String& fmt, const A&... a) {
    std::initializer_list<FormatArg> il = {FormatArg(a)...};
    return formatArgs(fmt, il.begin(), il.size());
}

template <class... A> inline String String::format(const String& fmt, const A&... a) {
    return formatImpl(fmt, a...);
}

} // namespace spd
