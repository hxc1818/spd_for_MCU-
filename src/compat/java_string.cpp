// SPD C++17 port -- String implementation.
#include "java_string.h"

namespace spd {

namespace {
// Code-unit (here: code point) iterator helper: maps a char index to a byte
// offset. O(n) but call sites are short-string; a cached-scanner would be
// premature for this codebase.
size_t byteOffsetOf(const std::string& d, int charIndex) {
    if (charIndex <= 0) return 0;
    size_t i = 0;
    int n = 0;
    while (i < d.size() && n < charIndex) {
        i += static_cast<size_t>(utf8SeqLen(d.data(), d.size(), i));
        ++n;
    }
    return i;
}
} // namespace

int String::length() const {
    int n = 0;
    size_t i = 0;
    while (i < d_.size()) {
        i += static_cast<size_t>(utf8SeqLen(d_.data(), d_.size(), i));
        ++n;
    }
    return n;
}

jchar String::charAt(int index) const {
    if (index < 0) throwJavaException("StringIndexOutOfBoundsException", "charAt(%d) length()=%d", index, length());
    size_t i = 0;
    int n = 0;
    while (i < d_.size()) {
        int len = 0;
        jchar c = utf8Decode(d_.data(), d_.size(), i, &len);
        if (n == index) return c;
        i += static_cast<size_t>(len);
        ++n;
    }
    throwJavaException("StringIndexOutOfBoundsException", "charAt(%d) length()=%d", index, length());
}

String String::substring(int beginIndex) const {
    return substring(beginIndex, length());
}

String String::substring(int beginIndex, int endIndex) const {
    int len = length();
    if (beginIndex < 0) throwJavaException("StringIndexOutOfBoundsException", "substring(%d,%d) length()=%d", beginIndex, endIndex, len);
    if (endIndex > len) throwJavaException("StringIndexOutOfBoundsException", "substring(%d,%d) length()=%d", beginIndex, endIndex, len);
    if (beginIndex > endIndex) throwJavaException("StringIndexOutOfBoundsException", "substring(%d,%d) begin > end", beginIndex, endIndex);
    if (beginIndex == endIndex) return String();
    size_t b = byteOffsetOf(d_, beginIndex);
    size_t e = byteOffsetOf(d_, endIndex);
    return String(d_.substr(b, e - b));
}

// --- searching -------------------------------------------------------------
int String::indexOf(jchar ch) const { return indexOf(ch, 0); }

int String::indexOf(jchar ch, int from) const {
    if (from < 0) from = 0;
    size_t i = 0;
    int n = 0;
    while (i < d_.size()) {
        int len = 0;
        jchar c = utf8Decode(d_.data(), d_.size(), i, &len);
        if (n >= from && c == ch) return n;
        i += static_cast<size_t>(len);
        ++n;
    }
    return -1;
}

int String::indexOf(const String& s) const { return indexOf(s, 0); }

int String::indexOf(const String& s, int from) const {
    if (s.d_.empty()) return from < 0 ? 0 : (from > length() ? length() : from);
    if (from < 0) from = 0;
    size_t startByte = byteOffsetOf(d_, from);
    size_t hit = d_.find(s.d_, startByte);
    if (hit == std::string::npos) return -1;
    // Convert the byte hit back to a code-point index.
    int n = 0;
    size_t i = 0;
    while (i < hit) {
        i += static_cast<size_t>(utf8SeqLen(d_.data(), d_.size(), i));
        ++n;
    }
    return n;
}

int String::lastIndexOf(jchar ch) const {
    int last = -1;
    size_t i = 0;
    int n = 0;
    while (i < d_.size()) {
        int len = 0;
        jchar c = utf8Decode(d_.data(), d_.size(), i, &len);
        if (c == ch) last = n;
        i += static_cast<size_t>(len);
        ++n;
    }
    return last;
}

int String::lastIndexOf(const String& s) const {
    if (s.d_.empty()) return length();
    size_t hit = d_.rfind(s.d_);
    if (hit == std::string::npos) return -1;
    int n = 0;
    size_t i = 0;
    while (i < hit) {
        i += static_cast<size_t>(utf8SeqLen(d_.data(), d_.size(), i));
        ++n;
    }
    return n;
}

bool String::startsWith(const String& s) const {
    return d_.size() >= s.d_.size() && d_.compare(0, s.d_.size(), s.d_) == 0;
}

bool String::endsWith(const String& s) const {
    return d_.size() >= s.d_.size() &&
           d_.compare(d_.size() - s.d_.size(), s.d_.size(), s.d_) == 0;
}

bool String::equalsIgnoreCase(const String& o) const {
    if (d_.size() != o.d_.size()) return false;
    for (size_t i = 0; i < d_.size(); ++i) {
        unsigned char a = static_cast<unsigned char>(d_[i]);
        unsigned char b = static_cast<unsigned char>(o.d_[i]);
        if (a == b) continue;
        // ASCII-only case folding; non-ASCII bytes must match exactly, which is
        // what "UTF-8-safe passthrough" means here.
        if (a < 0x80 && b < 0x80) {
            if (a >= 'A' && a <= 'Z') a = static_cast<unsigned char>(a + 32);
            if (b >= 'A' && b <= 'Z') b = static_cast<unsigned char>(b + 32);
            if (a == b) continue;
        }
        return false;
    }
    return true;
}

String String::toLowerCase() const {
    std::string out = d_;
    for (char& c : out)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + 32);
    return String(std::move(out));
}

String String::toUpperCase() const {
    std::string out = d_;
    for (char& c : out)
        if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 32);
    return String(std::move(out));
}

String String::trim() const {
    size_t b = 0, e = d_.size();
    while (b < e && static_cast<unsigned char>(d_[b]) <= 0x20) ++b;
    while (e > b && static_cast<unsigned char>(d_[e - 1]) <= 0x20) --e;
    return String(d_.substr(b, e - b));
}

// --- split -----------------------------------------------------------------
// Non-regex helper: this tree has no java_regex.cpp, so the separator is
// matched literally instead of through spd::Pattern. The JDK's
// String.split(char,limit)/Pattern.split bookkeeping is kept:
//
//   if (input.isEmpty()) return [input];           // [""]
//   index = 0; off = 0; matchLimited = (limit > 0);
//   while (match found at or after index) {
//       if (matchLimited && list.size() == limit-1) { add(input.substring(off)); return; }
//       if (matchStart == 0 && matchStart == matchEnd) { off = 1; continue; }  // zero-width match at 0
//       add(input.substring(off, matchStart));
//       off = matchEnd;
//   }
//   add(input.substring(off));
//   if (limit == 0) strip trailing empty strings
//
// The two quirks this gets right:
//   - a zero-width match at position 0 is *skipped* (it does not emit a leading
//     "");
//   - zero-width matches in the middle DO split.
StringArray String::split(const String& sep) const { return split(sep, 0); }

StringArray String::split(const String& sep, int limit) const {
    if (d_.empty()) {
        StringArray only;
        only.push_back(String());
        return only;
    }

    StringArray out;
    int off = 0;
    const bool matchLimited = limit > 0;
    int from = 0;

    while (from <= length()) {
        const int start = indexOf(sep, from);
        if (start < 0) break;
        const int end = start + sep.length();

        if (matchLimited && static_cast<int>(out.size()) == limit - 1) {
            out.push_back(substring(off));      // remaining input, unsplit
            return out;
        }
        if (start == 0 && start == end) {
            // Absurd zero-width match at the very start: skip one char.
            from = 1;
            off = 1;
            continue;
        }
        out.push_back(substring(off, start));
        off = end;
        from = (end == start) ? end + 1 : end;
    }
    out.push_back(substring(off));

    if (limit == 0) {
        // Strip trailing empty strings.
        while (out.size() > 1 && out.back().isEmpty()) out.pop_back();
    }
    return out;
}

// --- replace ---------------------------------------------------------------
String String::replace(jchar from, jchar to) const {
    if (from == to) return *this;
    std::string out;
    out.reserve(d_.size());
    size_t i = 0;
    while (i < d_.size()) {
        int len = 0;
        jchar c = utf8Decode(d_.data(), d_.size(), i, &len);
        if (c == from) utf8Append(out, to);
        else out.append(d_, i, static_cast<size_t>(len));
        i += static_cast<size_t>(len);
    }
    return String(std::move(out));
}

String String::replace(const String& from, const String& to) const {
    if (from.d_.empty() || d_.empty()) return *this;
    std::string out;
    out.reserve(d_.size());
    size_t pos = 0;
    while (true) {
        size_t hit = d_.find(from.d_, pos);
        if (hit == std::string::npos) { out.append(d_, pos, std::string::npos); break; }
        out.append(d_, pos, hit - pos);
        out += to.d_;
        pos = hit + from.d_.size();
    }
    return String(std::move(out));
}

// Non-regex helper (no java_regex.cpp in this tree): literal replacement.
String String::replaceAll(const String& from, const String& to) const {
    return replace(from, to);
}

String String::replaceFirst(const String& from, const String& to) const {
    if (from.d_.empty()) return *this;
    const size_t hit = d_.find(from.d_);
    if (hit == std::string::npos) return *this;
    std::string out = d_;
    out.replace(hit, from.d_.size(), to.d_);
    return String(std::move(out));
}

// --- hashCode / toCharArray ------------------------------------------------
int String::hashCode() const {
    // java.lang.String.hashCode over UTF-16 units: h = 31*h + unit. For ASCII
    // this equals the byte hash; for non-ASCII we hash code points, which
    // differs from Java but is only used for identity-ish keys here
    // (MissileWeapon's save-compat check uses getSimpleName(), which is ASCII).
    int32_t h = 0;
    size_t i = 0;
    while (i < d_.size()) {
        int len = 0;
        jchar c = utf8Decode(d_.data(), d_.size(), i, &len);
        h = 31 * h + static_cast<int32_t>(c);
        i += static_cast<size_t>(len);
    }
    return h;
}

std::vector<jchar> String::toCharArray() const {
    std::vector<jchar> out;
    out.reserve(d_.size());
    size_t i = 0;
    while (i < d_.size()) {
        int len = 0;
        out.push_back(utf8Decode(d_.data(), d_.size(), i, &len));
        i += static_cast<size_t>(len);
    }
    return out;
}

String concatAll(const String& a, jchar b) {
    std::string out = a.str();
    utf8Append(out, b);
    return String(std::move(out));
}

String operator+(const String& a, jchar b) { return concatAll(a, b); }

} // namespace spd
