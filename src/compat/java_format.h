// SPD C++17 port -- printf-style formatting, java.lang.String.format subset.
//
// Verbs actually used by the game (grepped): %02d, %d, %s, %c, plus %f with
// precision in a few places. Supported here:
//   conversions : d i u x X o c s S f e E g G b B %
//   flags       : - 0 + space # , (Java's locale grouping, always ',' groups)
//   width, precision, and the argument-index form is NOT supported.
// Java semantics that differ from C and are honoured here:
//   - %s on a null reference prints "null";
//   - %b prints "true"/"false" (never "1"/"0");
//   - %x/%o of a negative int prints the two's-complement value (Java widens to
//     unsigned for those conversions), so %x of -1 is "ffffffff";
//   - %d with a char argument prints its numeric code, as Java does.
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

    FormatArg() = default;
    FormatArg(const String& v) : kind(STRING), s(v) {}
    FormatArg(const char* v) : kind(STRING), s(v ? v : "null") {}
    FormatArg(bool v) : kind(BOOLEAN), b(v) {}
    FormatArg(char v) : kind(CHAR), c(static_cast<jchar>(static_cast<unsigned char>(v))) {}
    FormatArg(jchar v) : kind(CHAR), c(v) {}
    FormatArg(signed char v) : kind(INTEGRAL), i(v) {}
    FormatArg(unsigned char v) : kind(INTEGRAL), i(v) {}
    FormatArg(short v) : kind(INTEGRAL), i(v) {}
    FormatArg(unsigned short v) : kind(INTEGRAL), i(v) {}
    FormatArg(int v) : kind(INTEGRAL), i(v) {}
    FormatArg(unsigned int v) : kind(INTEGRAL), i(v) {}
    FormatArg(long v) : kind(INTEGRAL), i(v) {}
    FormatArg(unsigned long v) : kind(INTEGRAL), i(static_cast<long long>(v)) {}
    FormatArg(long long v) : kind(INTEGRAL), i(v) {}
    FormatArg(unsigned long long v) : kind(INTEGRAL), i(static_cast<long long>(v)) {}
    FormatArg(float v) : kind(FLOATING), d(v) {}
    FormatArg(double v) : kind(FLOATING), d(v) {}
};

// Engine. Throws (fatally) on a malformed or unsupported format string.
String formatArgs(const String& fmt, const FormatArg* args, size_t count);

template <class... A>
inline String formatImpl(const String& fmt, const A&... a) {
    std::initializer_list<FormatArg> il = {FormatArg(a)...};
    return formatArgs(fmt, il.begin(), il.size());
}

template <class... A> inline String String::format(const String& fmt, const A&... a) {
    return formatImpl(fmt, a...);
}

} // namespace spd
