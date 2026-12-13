// SPD C++17 port -- java.lang.String.format subset + java.text.DecimalFormat
// subset. See java_format.h for the contract and the documented deviations.
//
// HOW THE NUMBERS ARE PRODUCED
//   Java's Formatter for %f/%e/%g does not consume the exact binary expansion:
//   it starts from Double.toString's SHORTEST round-tripping decimal digits
//   and rounds those HALF_UP (this is why String.format("%.2f", 0.615) is
//   "0.62" while new DecimalFormat("#.##").format(0.615) is "0.61" -- the
//   latter rounds the EXACT binary value HALF_EVEN). The golden battery in
//   tests/messages pins both behaviours, including that divergence.
//   So: std::to_chars gives the shortest digits (Ryu, same selection rule as
//   Java's FloatingDecimal/Schubfach), then all rounding/rendering is done on
//   the decimal digit string with our own carry arithmetic -- no floating
//   point is involved after to_chars, and the output is deterministic.
//
//   decimalFormat() is the opposite: DecimalFormat rounds the EXACT value of
//   the double, HALF_EVEN. The exact value is computed with a small big
//   integer (mantissa * 2^exp, or mantissa * 5^-exp shifted by 10^exp), so no
//   precision is lost and ties round correctly.
//
// FATAL POLICY
//   Java throws IllegalFormatException and Messages.format() catches it,
//   logs, and returns the raw format string. The port has -fno-exceptions and
//   treats an uncaught Java exception as fatal (compat.h), so a malformed
//   format string, a missing argument or an argument/conversion mismatch
//   aborts loudly instead of printing something wrong. The golden harness
//   lists exactly which cases real Java rejects.

#include "java_format.h"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstring>
#include <string>
#include <vector>

namespace spd {
namespace {

// ---------------------------------------------------------------------------
// Decimal digit strings
// ---------------------------------------------------------------------------

// A decimal magnitude: value = 0.digits * 10^decExp, digits has no leading
// zero (except "0" itself) and usually no trailing zero.
struct Decimal {
    bool negative = false;
    std::string digits = "0";
    int decExp = 1;
};

bool isDigitChar(char c) { return c >= '0' && c <= '9'; }

// Parses the output of std::to_chars into a Decimal (value = 0.digits*10^decExp).
Decimal parseToChars(std::string s) {
    Decimal d;
    size_t i = 0;
    if (i < s.size() && s[i] == '-') {
        d.negative = true;
        ++i;
    }
    std::string mant = s.substr(i);
    int exp10 = 0;
    size_t epos = mant.find_first_of("eE");
    if (epos != std::string::npos) {
        exp10 = std::stoi(mant.substr(epos + 1));
        mant.resize(epos);
    }
    size_t dot = mant.find('.');
    int fracLen = 0;
    std::string all;
    if (dot != std::string::npos) {
        fracLen = static_cast<int>(mant.size() - dot - 1);
        all = mant.substr(0, dot) + mant.substr(dot + 1);
    } else {
        all = mant;
    }
    size_t lz = 0;
    while (lz < all.size() && all[lz] == '0') ++lz;
    all.erase(0, lz);
    int tz = 0;
    while (all.size() > 1 && all.back() == '0') {
        all.pop_back();
        ++tz;
    }
    if (all.empty()) all = "0";
    d.digits = all;
    d.decExp = static_cast<int>(all.size()) + exp10 - fracLen + tz;
    return d;
}

// Shortest round-tripping digits of a finite, non-zero float/double.
// Java's toString always has a fractional digit, so a one-digit shortest form
// is not enough in scientific notation: re-round to two significant digits
// and keep the result when it really has two (MIN_VALUE: "5E-324" is not
// Java, "4.9E-324" is).
template <class T>
Decimal shortestDecimal(T v) {
    Decimal d;
    d.negative = std::signbit(v);
    if (v == 0) {
        d.digits = "0";
        d.decExp = 1;
        return d;
    }
    char buf[64];
    auto res = std::to_chars(buf, buf + sizeof buf, v,
                             std::chars_format::scientific);
    d = parseToChars(std::string(buf, res.ptr));
    if (d.digits.size() == 1) {
        auto res2 = std::to_chars(buf, buf + sizeof buf, v,
                                 std::chars_format::scientific, 1);
        Decimal two = parseToChars(std::string(buf, res2.ptr));
        while (two.digits.size() > 1 && two.digits.back() == '0')
            two.digits.pop_back();
        if (two.digits.size() > 1) d = two;
    }
    return d;
}

// Rounds d to `keep` significant digits, HALF_UP (Java Formatter).
void roundHalfUp(Decimal& d, int keep) {
    if (keep >= static_cast<int>(d.digits.size())) return;
    if (keep < 0) {
        d.digits = "0";
        d.decExp = 1;
        return;
    }
    const char next = d.digits[keep];
    if (keep == 0) {
        if (next >= '5') {
            d.digits = "1";
            d.decExp += 1;
        } else {
            d.digits = "0";
            d.decExp = 1;
        }
        return;
    }
    d.digits.resize(keep);
    if (next >= '5') {
        int i = keep - 1;
        while (i >= 0 && d.digits[i] == '9') {
            d.digits[i] = '0';
            --i;
        }
        if (i < 0) {
            d.digits = "1";
            d.decExp += 1;
        } else {
            ++d.digits[i];
        }
    }
}

// Rounds d to `keep` significant digits, HALF_EVEN (java.text.DecimalFormat).
void roundHalfEven(Decimal& d, int keep) {
    if (keep >= static_cast<int>(d.digits.size())) return;
    if (keep < 0) {
        d.digits = "0";
        d.decExp = 1;
        return;
    }
    auto tailNonZero = [&](int from) {
        for (int i = from; i < static_cast<int>(d.digits.size()); ++i)
            if (d.digits[i] != '0') return true;
        return false;
    };
    bool up = false;
    if (keep == 0) {
        const char next = d.digits[0];
        if (next > '5') up = true;
        else if (next == '5') up = tailNonZero(1);  // tie: last kept digit is 0, even
        if (up) {
            d.digits = "1";
            d.decExp += 1;
        } else {
            d.digits = "0";
            d.decExp = 1;
        }
        return;
    }
    const char next = d.digits[keep];
    if (next > '5') up = true;
    else if (next < '5') up = false;
    else if (tailNonZero(keep + 1)) up = true;
    else up = ((d.digits[keep - 1] - '0') & 1) != 0;
    d.digits.resize(keep);
    if (up) {
        int i = keep - 1;
        while (i >= 0 && d.digits[i] == '9') {
            d.digits[i] = '0';
            --i;
        }
        if (i < 0) {
            d.digits = "1";
            d.decExp += 1;
        } else {
            ++d.digits[i];
        }
    }
}

std::string groupDigits(const std::string& s) {
    std::string out;
    const int n = static_cast<int>(s.size());
    for (int i = 0; i < n; ++i) {
        if (i > 0 && (n - i) % 3 == 0) out += ',';
        out += s[i];
    }
    return out;
}

// Fixed-point rendering of an already-rounded Decimal.
std::string renderFixed(const Decimal& d, int fracDigits, bool grouping,
                        bool forcePoint) {
    std::string ip;
    if (d.decExp <= 0) {
        ip = "0";
    } else {
        const size_t take = std::min<size_t>(static_cast<size_t>(d.decExp),
                                            d.digits.size());
        ip = d.digits.substr(0, take);
        if (static_cast<int>(ip.size()) < d.decExp)
            ip.append(static_cast<size_t>(d.decExp - static_cast<int>(ip.size())),
                      '0');
    }
    std::string fp;
    if (d.decExp <= 0) {
        fp.assign(static_cast<size_t>(-d.decExp), '0');
        fp += d.digits;
    } else if (static_cast<size_t>(d.decExp) < d.digits.size()) {
        fp = d.digits.substr(static_cast<size_t>(d.decExp));
    }
    if (static_cast<int>(fp.size()) < fracDigits)
        fp.append(static_cast<size_t>(fracDigits - static_cast<int>(fp.size())),
                  '0');
    else if (static_cast<int>(fp.size()) > fracDigits)
        fp.resize(static_cast<size_t>(fracDigits));

    if (grouping) ip = groupDigits(ip);
    std::string out = ip;
    if (fracDigits > 0 || forcePoint) {
        out += '.';
        out += fp;
    }
    return out;
}

// Scientific rendering of an already-rounded Decimal: d.ddde+XX / d.dddE+XX.
std::string renderScientific(const Decimal& d, int fracDigits, bool upper,
                             bool forcePoint) {
    std::string mant = d.digits.empty() ? "0" : d.digits.substr(0, 1);
    std::string rest = d.digits.size() > 1 ? d.digits.substr(1) : std::string();
    if (static_cast<int>(rest.size()) < fracDigits)
        rest.append(static_cast<size_t>(fracDigits - static_cast<int>(rest.size())),
                    '0');
    else if (static_cast<int>(rest.size()) > fracDigits)
        rest.resize(static_cast<size_t>(fracDigits));

    const int exp = d.decExp - 1;
    std::string out = mant;
    if (fracDigits > 0 || forcePoint) {
        out += '.';
        out += rest;
    }
    out += upper ? 'E' : 'e';
    out += exp < 0 ? '-' : '+';
    std::string es = std::to_string(exp < 0 ? -exp : exp);
    if (es.size() < 2) es.insert(es.begin(), '0');
    out += es;
    return out;
}

std::string upperAscii(std::string s) {
    for (char& c : s)
        if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
    return s;
}

[[noreturn]] void formatError(const char* what) {
    throwJavaException("IllegalFormatException", "%s", what);
}

// ---------------------------------------------------------------------------
// Java primitive toString
// ---------------------------------------------------------------------------

std::string doubleToStringDigits(const Decimal& d) {
    std::string out;
    if (d.negative) out += '-';
    const std::string& dig = d.digits;
    if (d.decExp > 0 && d.decExp <= 7) {
        if (static_cast<int>(dig.size()) <= d.decExp) {
            out += dig;
            out.append(static_cast<size_t>(d.decExp - static_cast<int>(dig.size())),
                       '0');
            out += ".0";
        } else {
            out += dig.substr(0, static_cast<size_t>(d.decExp));
            out += '.';
            out += dig.substr(static_cast<size_t>(d.decExp));
        }
    } else if (d.decExp <= 0 && d.decExp > -3) {
        out += "0.";
        out.append(static_cast<size_t>(-d.decExp), '0');
        out += dig;
    } else {
        out += dig[0];
        out += '.';
        if (dig.size() > 1) out += dig.substr(1);
        else out += '0';
        out += 'E';
        out += std::to_string(d.decExp - 1);
    }
    return out;
}

// ---------------------------------------------------------------------------
// Format spec parsing
// ---------------------------------------------------------------------------

struct Spec {
    int argIndex = -1;  // explicit n$ (0-based), -1 = ordinary
    bool minus = false, zero = false, plus = false, space = false;
    bool alt = false, group = false;
    int width = 0;
    bool hasWidth = false;
    int precision = -1;
    char conv = 0;
};

bool isFlagChar(char c) {
    return c == '-' || c == '0' || c == '+' || c == ' ' || c == '#' || c == ',';
}

void setFlag(Spec& s, char c) {
    bool* slot = nullptr;
    switch (c) {
        case '-': slot = &s.minus; break;
        case '0': slot = &s.zero; break;
        case '+': slot = &s.plus; break;
        case ' ': slot = &s.space; break;
        case '#': slot = &s.alt; break;
        case ',': slot = &s.group; break;
    }
    if (*slot) throwJavaException("DuplicateFormatFlagsException", "flag %c", c);
    *slot = true;
}

// ---------------------------------------------------------------------------
// %f / %e / %g on a FormatArg
// ---------------------------------------------------------------------------

std::string formatFloatConv(const FormatArg& a, char conv, int precision,
                            bool alt, bool group) {
    if (a.kind != FormatArg::FLOATING)
        throwJavaException("IllegalFormatConversionException",
                           "floating conversion for a non-floating argument");
    const int p = precision < 0 ? 6 : precision;
    const bool upper = conv == 'E' || conv == 'G';

    // A Float argument is widened to double first (Java's Formatter does
    // exactly that), so the digit source is always the double's shortest
    // decimal form -- which for a widened float is the float's exact value.
    if (std::isnan(a.d)) {
        std::string s = "NaN";
        return upper ? upperAscii(s) : s;
    }
    if (std::isinf(a.d)) {
        std::string s;
        if (a.d < 0) s += '-';
        s += "Infinity";
        return upper ? upperAscii(s) : s;
    }
    const bool negative = std::signbit(a.d);

    Decimal d = shortestDecimal(a.d);
    std::string body;
    if (conv == 'f' || conv == 'F') {
        roundHalfUp(d, d.decExp + p);
        body = renderFixed(d, p, group, alt);
    } else if (conv == 'e' || conv == 'E') {
        roundHalfUp(d, p + 1);
        body = renderScientific(d, p, upper, alt);
    } else {  // g / G
        const int prec = p == 0 ? 1 : p;
        roundHalfUp(d, prec);
        const int exp = d.decExp - 1;
        if (exp < -4 || exp >= prec) {
            body = renderScientific(d, prec - 1, upper, alt);
        } else {
            int frac = prec - d.decExp;
            if (frac < 0) frac = 0;
            body = renderFixed(d, frac, group, alt);
            if (upper) body = upperAscii(body);
        }
    }
    // BigDecimal keeps the sign of -0.0, and so does Java's output.
    if (negative) body.insert(body.begin(), '-');
    return body;
}

// ---------------------------------------------------------------------------
// Integral conversions
// ---------------------------------------------------------------------------

// The two's-complement value at the argument's own bit width (Java widens
// int/long to unsigned for %x/%o/%u).
unsigned long long unsignedBits(const FormatArg& a) {
    if (a.width == 64) return static_cast<unsigned long long>(a.i);
    return static_cast<unsigned long long>(static_cast<uint32_t>(a.i));
}

std::string toBase(unsigned long long v, int base, bool upper) {
    if (v == 0) return "0";
    const char* lo = upper ? "0123456789ABCDEF" : "0123456789abcdef";
    std::string out;
    while (v) {
        out.insert(out.begin(), lo[v % static_cast<unsigned>(base)]);
        v /= static_cast<unsigned>(base);
    }
    return out;
}

// ---------------------------------------------------------------------------
// Justification
// ---------------------------------------------------------------------------

std::string justify(const std::string& signPrefix, const std::string& body,
                    const Spec& sp, bool allowZero) {
    const size_t total = signPrefix.size() + body.size();
    if (!sp.hasWidth || sp.width <= static_cast<int>(total))
        return signPrefix + body;
    const size_t pad = static_cast<size_t>(sp.width) - total;
    if (sp.minus) return signPrefix + body + std::string(pad, ' ');
    if (sp.zero && allowZero && !sp.minus)
        return signPrefix + std::string(pad, '0') + body;
    return std::string(pad, ' ') + signPrefix + body;
}

std::string signOf(const FormatArg& a, const Spec& sp, bool negative) {
    if (negative) return "-";
    if (sp.plus) return "+";
    if (sp.space) return " ";
    return "";
}

}  // namespace

// ---------------------------------------------------------------------------
// java.lang.String.format subset
// ---------------------------------------------------------------------------

String formatArgs(const String& fmt, const FormatArg* args, size_t count) {
    const std::string& f = fmt.str();
    std::string out;
    size_t i = 0;
    size_t ordinary = 0;  // next implicit argument, 0-based

    while (i < f.size()) {
        const char c = f[i++];
        if (c != '%') {
            out += c;
            continue;
        }
        Spec sp;
        // [argument_index$]
        size_t j = i;
        while (j < f.size() && isDigitChar(f[j])) ++j;
        if (j > i && j < f.size() && f[j] == '$') {
            long long idx = 0;
            for (size_t k = i; k < j; ++k) idx = idx * 10 + (f[k] - '0');
            if (idx <= 0) formatError("argument index must be positive");
            sp.argIndex = static_cast<int>(idx - 1);
            i = j + 1;
        }
        // flags
        while (i < f.size() && isFlagChar(f[i])) setFlag(sp, f[i++]);
        if (sp.minus && sp.zero)
            formatError("flags '-' and '0' are mutually exclusive");
        if (sp.plus && sp.space)
            formatError("flags '+' and ' ' are mutually exclusive");
        // width
        if (i < f.size() && isDigitChar(f[i])) {
            long long w = 0;
            while (i < f.size() && isDigitChar(f[i])) w = w * 10 + (f[i++] - '0');
            if (w > 1000000) formatError("width too large");
            sp.width = static_cast<int>(w);
            sp.hasWidth = true;
        }
        // precision
        if (i < f.size() && f[i] == '.') {
            ++i;
            long long p = 0;
            bool any = false;
            while (i < f.size() && isDigitChar(f[i])) {
                any = true;
                p = p * 10 + (f[i++] - '0');
            }
            (void)any;
            if (p > 1000000) formatError("precision too large");
            sp.precision = static_cast<int>(p);
        }
        if (i >= f.size()) formatError("dangling % at end of format string");
        sp.conv = f[i++];

        if (sp.conv == '%') {
            if (sp.argIndex >= 0 || sp.plus || sp.space || sp.alt || sp.group ||
                sp.zero || sp.precision >= 0)
                formatError("bad flags for %%");
            out += '%';
            continue;
        }
        if (sp.conv == 'n') {
            // Not part of the ported subset (no platform line separator in
            // game text); Java would emit the system line separator.
            formatError("unsupported conversion %n");
        }

        const size_t idx = sp.argIndex >= 0 ? static_cast<size_t>(sp.argIndex)
                                            : ordinary++;
        if (idx >= count)
            throwJavaException("MissingFormatArgumentException",
                               "missing argument %d for %%%c",
                               static_cast<int>(idx) + 1, sp.conv);
        const FormatArg& a = args[idx];

        switch (sp.conv) {
            case 'd':
            case 'i':
            case 'u': {
                if (sp.alt) formatError("%# not allowed with integral conversion");
                if (sp.precision >= 0)
                    formatError("precision not allowed with integral conversion");
                if (a.kind == FormatArg::CHAR)
                    throwJavaException("IllegalFormatConversionException",
                                       "%c != char", sp.conv);
                if (a.kind != FormatArg::INTEGRAL)
                    throwJavaException("IllegalFormatConversionException",
                                       "%c != %s", sp.conv, "argument");
                const bool neg = sp.conv == 'u' ? false : a.i < 0;
                unsigned long long mag;
                if (sp.conv == 'u') {
                    mag = unsignedBits(a);
                } else {
                    mag = neg ? static_cast<unsigned long long>(-(a.i + 1)) + 1ULL
                              : static_cast<unsigned long long>(a.i);
                }
                std::string digits = std::to_string(mag);
                if (sp.group) digits = groupDigits(digits);
                out += justify(signOf(a, sp, neg), digits, sp, true);
                break;
            }
            case 'o':
            case 'x':
            case 'X': {
                if (sp.plus || sp.space)
                    formatError("sign flag not allowed with %o/%x");
                if (sp.group)
                    formatError("',' flag not allowed with %o/%x");
                if (sp.precision >= 0)
                    formatError("precision not allowed with %o/%x");
                if (a.kind == FormatArg::CHAR)
                    throwJavaException("IllegalFormatConversionException",
                                       "%c != char", sp.conv);
                if (a.kind != FormatArg::INTEGRAL)
                    throwJavaException("IllegalFormatConversionException",
                                       "%c != %s", sp.conv, "argument");
                const bool upper = sp.conv == 'X';
                const int base = sp.conv == 'o' ? 8 : 16;
                std::string digits = toBase(unsignedBits(a), base, upper);
                std::string prefix;
                if (sp.alt) {
                    if (sp.conv == 'o') {
                        prefix = "0";
                    } else if (sp.conv == 'x') {
                        prefix = "0x";
                    } else {
                        prefix = "0X";
                    }
                }
                out += justify(prefix, digits, sp, true);
                break;
            }
            case 'c':
            case 'C': {
                if (sp.plus || sp.space || sp.alt || sp.group || sp.zero ||
                    sp.precision >= 0)
                    formatError("bad flags for %c");
                std::string body;
                if (a.kind == FormatArg::CHAR) {
                    utf8Append(body, a.c);
                } else if (a.kind == FormatArg::INTEGRAL) {
                    if (a.width == 64)
                        throwJavaException("IllegalFormatConversionException",
                                           "%c != long", sp.conv);
                    const long long cp = a.i;
                    if (cp < 0 || cp > 0x10FFFF)
                        throwJavaException("IllegalFormatCodePointException",
                                           "code point %lld", cp);
                    utf8Append(body, static_cast<jchar>(cp));
                } else {
                    throwJavaException("IllegalFormatConversionException",
                                       "%c != argument", sp.conv);
                }
                if (sp.conv == 'C') body = upperAscii(body);
                out += justify("", body, sp, false);
                break;
            }
            case 's':
            case 'S': {
                if (sp.plus || sp.space || sp.alt || sp.group || sp.zero)
                    formatError("bad flags for %s");
                std::string body;
                switch (a.kind) {
                    case FormatArg::STRING: body = a.s.str(); break;
                    case FormatArg::BOOLEAN: body = a.b ? "true" : "false"; break;
                    case FormatArg::CHAR: utf8Append(body, a.c); break;
                    case FormatArg::INTEGRAL: body = std::to_string(a.i); break;
                    case FormatArg::FLOATING: {
                        if (std::isnan(a.d)) body = "NaN";
                        else if (std::isinf(a.d))
                            body = a.d < 0 ? "-Infinity" : "Infinity";
                        else if (a.width == 32)
                            body = doubleToStringDigits(
                                shortestDecimal(static_cast<float>(a.d)));
                        else
                            body = doubleToStringDigits(shortestDecimal(a.d));
                        break;
                    }
                }
                if (sp.precision >= 0) {
                    // Java counts UTF-16 units; we count code points (the
                    // documented String deviation, see java_string.h).
                    size_t k = 0;
                    int n = 0;
                    while (k < body.size() && n < sp.precision) {
                        k += static_cast<size_t>(utf8SeqLen(body.data(), body.size(), k));
                        ++n;
                    }
                    body.resize(k);
                }
                if (sp.conv == 'S') body = upperAscii(body);
                out += justify("", body, sp, false);
                break;
            }
            case 'b':
            case 'B': {
                if (sp.plus || sp.space || sp.alt || sp.group || sp.zero ||
                    sp.precision >= 0)
                    formatError("bad flags for %b");
                // No null-reference kind: every argument is a value, so the
                // Java "null -> false" rule has no C++ counterpart here
                // (documented in java_format.h).
                std::string body =
                    (a.kind == FormatArg::BOOLEAN && !a.b) ? "false" : "true";
                if (sp.conv == 'B') body = upperAscii(body);
                out += justify("", body, sp, false);
                break;
            }
            case 'f':
            case 'e':
            case 'E':
            case 'g':
            case 'G': {
                std::string body =
                    formatFloatConv(a, sp.conv, sp.precision, sp.alt, sp.group);
                // NaN/Infinity never take the '+'/' ' flags in Java.
                const bool special = std::isnan(a.d) || std::isinf(a.d);
                std::string sign;
                if (!special) {
                    if (!body.empty() && body[0] == '-') {
                        sign = "-";
                        body.erase(0, 1);
                    } else {
                        sign = signOf(a, sp, false);
                    }
                }
                out += justify(sign, body, sp, true);
                break;
            }
            default:
                throwJavaException("UnknownFormatConversionException",
                                   "conversion %%%c", sp.conv);
        }
    }
    return String(std::move(out));
}

// ---------------------------------------------------------------------------
// java.text.DecimalFormat subset
// ---------------------------------------------------------------------------

namespace {

// Exact decimal magnitude of a finite non-zero double (see file header).
Decimal exactDecimal(double v) {
    uint64_t bits = 0;
    std::memcpy(&bits, &v, sizeof bits);
    const int be = static_cast<int>((bits >> 52) & 0x7ff);
    uint64_t mant = bits & ((1ULL << 52) - 1);
    int e2;
    if (be == 0) {
        e2 = -1074;
    } else {
        mant |= 1ULL << 52;
        e2 = be - 1075;
    }

    // Big integer in base 1e9, least significant limb first.
    const uint32_t BASE = 1000000000u;
    std::vector<uint32_t> big;
    {
        uint64_t m = mant;
        while (m) {
            big.push_back(static_cast<uint32_t>(m % BASE));
            m /= BASE;
        }
        if (big.empty()) big.push_back(0);
    }
    auto mulSmall = [&](uint32_t f) {
        uint64_t carry = 0;
        for (uint32_t& limb : big) {
            uint64_t cur = static_cast<uint64_t>(limb) * f + carry;
            limb = static_cast<uint32_t>(cur % BASE);
            carry = cur / BASE;
        }
        while (carry) {
            big.push_back(static_cast<uint32_t>(carry % BASE));
            carry /= BASE;
        }
    };
    // 2^29 and 5^13 fit a limb multiply and keep this fast enough.
    static const uint32_t P2 = 1u << 29;   // 2^29
    static const uint32_t P5 = 1220703125u;  // 5^13
    if (e2 >= 0) {
        int n = e2;
        while (n >= 29) { mulSmall(P2); n -= 29; }
        if (n) mulSmall(1u << n);
    } else {
        int n = -e2;
        while (n >= 13) { mulSmall(P5); n -= 13; }
        if (n) {
            uint32_t p = 1;
            while (n--) p *= 5;
            mulSmall(p);
        }
    }

    std::string digits;
    for (size_t k = big.size(); k-- > 0;) {
        std::string part = std::to_string(big[k]);
        if (k + 1 != big.size())
            part.insert(0, 9 - part.size(), '0');
        digits += part;
    }
    size_t lz = 0;
    while (lz + 1 < digits.size() && digits[lz] == '0') ++lz;
    digits.erase(0, lz);
    int tz = 0;
    while (digits.size() > 1 && digits.back() == '0') {
        digits.pop_back();
        ++tz;
    }
    (void)tz;
    Decimal d;
    d.negative = std::signbit(v);
    d.digits = digits;
    // value = big * 10^(e2) when e2 < 0, else big; big has (digits+tz) digits.
    d.decExp = static_cast<int>(digits.size()) + tz + (e2 < 0 ? e2 : 0);
    return d;
}

struct DecPattern {
    int minInt = 1;
    int maxFrac = 0;
    int minFrac = 0;
    bool grouping = false;
    std::string suffix;
};

DecPattern parseDecimalPattern(const String& pattern) {
    const std::string& p = pattern.str();
    DecPattern out;
    size_t i = 0;
    // Prefix literals up to the first digit placeholder are not used by the
    // game's patterns; a '$' or '%' prefix would need real support.
    while (i < p.size() && p[i] != '#' && p[i] != '0') {
        if (p[i] == ';' || p[i] == 'E')
            formatError("unsupported DecimalFormat pattern");
        ++i;  // literal prefix
    }
    if (i > 0) {
        // Keep a literal prefix by treating it as part of the suffix? No:
        // game patterns have no prefix. Refuse rather than print wrongly.
        formatError("DecimalFormat prefix literals are not supported");
    }
    int intZeros = 0;
    int intHashes = 0;
    bool seenDigit = false;
    for (; i < p.size(); ++i) {
        const char c = p[i];
        if (c == '0' || c == '#') {
            seenDigit = true;
            if (c == '0') ++intZeros; else ++intHashes;
        } else if (c == ',') {
            // Java accepts grouping here; the port refuses it because the
            // game's own DecimalFormat patterns never group (documented in
            // tests/messages/java/README.md).
            formatError("DecimalFormat grouping is not supported");
        } else if (c == '.') {
            ++i;
            break;
        } else {
            break;
        }
    }
    (void)intHashes;
    (void)seenDigit;
    out.minInt = intZeros > 0 ? intZeros : 1;
    bool fracStarted = false;
    for (; i < p.size(); ++i) {
        const char c = p[i];
        if (c == '0') {
            fracStarted = true;
            ++out.maxFrac;
            ++out.minFrac;
        } else if (c == '#') {
            fracStarted = true;
            ++out.maxFrac;
        } else {
            break;
        }
    }
    if (fracStarted && out.maxFrac == 0)
        formatError("unsupported DecimalFormat pattern");
    // Whatever remains is a literal suffix (the game's "#.##x").
    out.suffix = p.substr(i);
    for (char c : out.suffix) {
        if (c == ';' || c == 'E' || c == '\'')
            formatError("unsupported DecimalFormat pattern");
    }
    return out;
}

}  // namespace

String decimalFormat(const String& pattern, double value, jchar decimalSeparator) {
    const DecPattern pat = parseDecimalPattern(pattern);

    // DecimalFormat returns early for NaN: no prefix/suffix, no sign.
    if (std::isnan(value)) return String("NaN");

    std::string body;
    bool negative = false;
    if (std::isinf(value)) {
        negative = value < 0;
        body = "\xE2\x88\x9E";  // U+221E, DecimalFormatSymbols' infinity
    } else {
        Decimal d;
        if (value == 0) {
            d.negative = std::signbit(value);
            d.digits = "0";
            d.decExp = 1;
        } else {
            d = exactDecimal(value);
        }
        negative = d.negative;
        roundHalfEven(d, d.decExp + pat.maxFrac);
        body = renderFixed(d, pat.maxFrac, pat.grouping, false);
        // Strip fraction zeros down to the pattern minimum.
        if (pat.maxFrac > 0) {
            size_t dot = body.find('.');
            if (dot != std::string::npos) {
                while (static_cast<int>(body.size() - dot - 1) > pat.minFrac &&
                       body.back() == '0')
                    body.pop_back();
                if (dot + 1 == body.size() && pat.minFrac == 0) body.pop_back();
            }
        }
        // Minimum integer digits.
        std::string ip = body;
        size_t dot = ip.find('.');
        if (dot != std::string::npos) ip.resize(dot);
        if (static_cast<int>(ip.size()) < pat.minInt)
            body.insert(0, static_cast<size_t>(pat.minInt - static_cast<int>(ip.size())), '0');
    }
    if (decimalSeparator != '.' && !body.empty()) {
        size_t dot = body.find('.');
        if (dot != std::string::npos) {
            std::string repl;
            utf8Append(repl, decimalSeparator);
            body.replace(dot, 1, repl);
        }
    }
    body += pat.suffix;
    return String(negative ? "-" + body : body);
}

// ---------------------------------------------------------------------------
// Java primitive toString helpers (shared with the tests)
// ---------------------------------------------------------------------------

String javaDoubleToString(double v) {
    if (std::isnan(v)) return String("NaN");
    if (std::isinf(v)) return String(v < 0 ? "-Infinity" : "Infinity");
    if (v == 0) return String(std::signbit(v) ? "-0.0" : "0.0");
    return String(doubleToStringDigits(shortestDecimal(v)));
}

String javaFloatToString(float v) {
    if (std::isnan(v)) return String("NaN");
    if (std::isinf(v)) return String(v < 0 ? "-Infinity" : "Infinity");
    if (v == 0) return String(std::signbit(v) ? "-0.0" : "0.0");
    return String(doubleToStringDigits(shortestDecimal(v)));
}

String javaIntegerToHexString(int32_t v) {
    return String(toBase(static_cast<uint32_t>(v), 16, false));
}

}  // namespace spd
