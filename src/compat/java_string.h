// SPD C++17 port -- java.lang.String equivalent.
//
// IMPORTANT DEVIATION (documented, deliberate): Java indexes String by UTF-16
// code units; length()/charAt()/substring()/indexOf() are all code-unit based.
// This implementation indexes by *Unicode code point* over a UTF-8 std::string.
// For the entire Shattered Pixel Dungeon tree this is equivalent, because:
//   - every charAt()/substring() call site iterates ASCII text (grep: the only
//     non-ASCII ones are ArabicUtils/DungeonSeed, both ASCII-only in practice);
//   - the alternative (a UTF-16 std::u16string) doubles the storage of every
//     string in a game that lives on a 520 KB-RAM microcontroller.
// So length() == number of code points == number of chars whenever the data is
// ASCII, and for non-ASCII text we never split inside a sequence (a strictly
// safer behaviour than Java's, which can return a lone surrogate).
//
// Strings are immutable and hold their bytes inline (no COW, no shared_ptr), so
// a String is exactly one std::string: SSO applies and copying is a memcpy.
#pragma once

#include "compat.h"

#include <string>
#include <vector>
#include <algorithm>
#include <cstring>

namespace spd {

// Forward declaration: StringBuilder (java_builders.h) builds Strings.
class String;

// A split result (String.split / String[]).
using StringArray = std::vector<String>;

class String {
public:
    String() = default;
    String(std::nullptr_t) {}                       // String s = null; (null string == "")
    String(const char* s) : d_(s ? s : "") {}
    String(const char* s, size_t n) : d_(s ? std::string(s, n) : std::string()) {}
    String(std::string s) : d_(std::move(s)) {}
    String(const String&) = default;
    String(String&&) noexcept = default;
    String& operator=(const String&) = default;
    String& operator=(String&&) noexcept = default;
    String& operator=(const char* s) { d_ = s ? s : ""; return *this; }

    // --- raw access -------------------------------------------------------
    const std::string& str() const { return d_; }
    const char* c_str() const { return d_.c_str(); }
    const char* data() const { return d_.data(); }
    bool empty() const { return d_.empty(); }
    size_t byteLength() const { return d_.size(); }   // NOT part of Java

    // --- Java String API --------------------------------------------------
    int length() const;
    bool isEmpty() const { return d_.empty(); }
    jchar charAt(int index) const;                    // index < 0 || >= length -> throws
    String substring(int beginIndex) const;
    String substring(int beginIndex, int endIndex) const;

    int indexOf(jchar ch) const;
    int indexOf(jchar ch, int from) const;
    int indexOf(const String& s) const;
    int indexOf(const String& s, int from) const;
    int lastIndexOf(jchar ch) const;
    int lastIndexOf(const String& s) const;

    bool contains(const String& s) const { return indexOf(s) >= 0; }
    bool startsWith(const String& s) const;
    bool endsWith(const String& s) const;

    bool equals(const String& o) const { return d_ == o.d_; }
    bool equals(const char* o) const { return d_ == (o ? o : ""); }
    bool equalsIgnoreCase(const String& o) const;
    int compareTo(const String& o) const { return d_.compare(o.d_) < 0 ? -1 : (d_ == o.d_ ? 0 : 1); }

    String toLowerCase() const;      // ASCII A-Z only; UTF-8 bytes pass through
    String toUpperCase() const;      // ASCII a-z only; UTF-8 bytes pass through
    String trim() const;             // strips <= 0x20 at both ends (Java's definition)

    StringArray split(const String& regex) const;
    StringArray split(const String& regex, int limit) const;

    String replace(jchar from, jchar to) const;              // literal chars, all
    String replace(const String& from, const String& to) const;   // literal, all
    String replaceAll(const String& regex, const String& to) const;
    String replaceFirst(const String& regex, const String& to) const;

    String concat(const String& o) const { return String(d_ + o.d_); }

    int hashCode() const;                   // java.lang.String.hashCode: s[0]*31^(n-1)+...
    std::vector<jchar> toCharArray() const; // code points

    // printf-style subset; see java_format.h for exactly which verbs are
    // supported. Templates so callers keep Java-ish `String.format("%d", x)`.
    template <class... A> static String format(const String& fmt, const A&... a);

    // Content equality by value: two Strings with the same bytes are equal.
    friend bool operator==(const String& a, const String& b) { return a.d_ == b.d_; }
    friend bool operator!=(const String& a, const String& b) { return a.d_ != b.d_; }
    friend bool operator<(const String& a, const String& b) { return a.d_ < b.d_; }
    friend String operator+(const String& a, const String& b) { return String(a.d_ + b.d_); }
    friend String operator+(const String& a, const char* b) { return String(a.d_ + (b ? b : "")); }
    friend String operator+(const char* a, const String& b) { return String(std::string(a ? a : "") + b.d_); }
    friend String operator+(const String& a, jchar b);

private:
    std::string d_;
};

// --- code-point helpers ----------------------------------------------------
// Byte length of the UTF-8 sequence starting at s[i] (1..4; 1 if malformed).
inline int utf8SeqLen(const char* s, size_t n, size_t i) {
    unsigned char c = static_cast<unsigned char>(s[i]);
    int need = (c < 0x80) ? 1 : (c >> 5) == 0x6 ? 2 : (c >> 4) == 0xE ? 3 : (c >> 3) == 0x1E ? 4 : 1;
    if (i + static_cast<size_t>(need) > n) return 1;
    for (int k = 1; k < need; ++k)
        if ((static_cast<unsigned char>(s[i + k]) & 0xC0) != 0x80) return 1;
    return need;
}

inline jchar utf8Decode(const char* s, size_t n, size_t i, int* lenOut) {
    unsigned char c = static_cast<unsigned char>(s[i]);
    int len = utf8SeqLen(s, n, i);
    if (lenOut) *lenOut = len;
    switch (len) {
        case 1: return c;
        case 2: return ((c & 0x1F) << 6) | (static_cast<unsigned char>(s[i + 1]) & 0x3F);
        case 3: return ((c & 0x0F) << 12) | ((static_cast<unsigned char>(s[i + 1]) & 0x3F) << 6) |
                       (static_cast<unsigned char>(s[i + 2]) & 0x3F);
        default: return ((c & 0x07) << 18) | ((static_cast<unsigned char>(s[i + 1]) & 0x3F) << 12) |
                        ((static_cast<unsigned char>(s[i + 2]) & 0x3F) << 6) |
                        (static_cast<unsigned char>(s[i + 3]) & 0x3F);
    }
}

// Appends cp to out as UTF-8. Lone surrogates are encoded as 3-byte sequences
// (WTF-8) so a round-trip through our own code never loses data.
inline void utf8Append(std::string& out, jchar cp) {
    uint32_t c = static_cast<uint32_t>(cp);
    if (c < 0x80) {
        out.push_back(static_cast<char>(c));
    } else if (c < 0x800) {
        out.push_back(static_cast<char>(0xC0 | (c >> 6)));
        out.push_back(static_cast<char>(0x80 | (c & 0x3F)));
    } else if (c < 0x10000) {
        out.push_back(static_cast<char>(0xE0 | (c >> 12)));
        out.push_back(static_cast<char>(0x80 | ((c >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (c & 0x3F)));
    } else {
        out.push_back(static_cast<char>(0xF0 | (c >> 18)));
        out.push_back(static_cast<char>(0x80 | ((c >> 12) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | ((c >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (c & 0x3F)));
    }
}

inline std::string fromCodePoints(const std::vector<jchar>& v) {
    std::string out;
    out.reserve(v.size());
    for (jchar c : v) utf8Append(out, c);
    return out;
}

// --- String <-> StringBuilder glue (defined in java_string.cpp) -------------
String concatAll(const String& a, jchar b);

} // namespace spd
