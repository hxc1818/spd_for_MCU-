// SPD C++17 port -- java.lang.StringBuilder.
//
// Also provides StringBuilder-like helpers the port needs. Appends are byte
// appends into a std::string, so building a 4 KB log line does not allocate per
// character. `toString()` copies, exactly as Java's does.
//
// Deviation: Java has `append(char)` where char is a UTF-16 unit; ours is a
// code point. For ASCII (all game text) identical.
#pragma once

#include "compat.h"
#include "java_string.h"
#include "java_format.h"
#include "java_math.h"

#include <string>

namespace spd {

class StringBuilder {
public:
    StringBuilder() = default;
    explicit StringBuilder(int capacity) { s_.reserve(static_cast<size_t>(capacity > 0 ? capacity : 0)); }
    StringBuilder(const String& init) : s_(init.str()) {}
    StringBuilder(const char* init) : s_(init ? init : "") {}

    int length() const { return static_cast<int>(s_.size()); }   // chars (ASCII); see String note
    int size() const { return length(); }
    bool isEmpty() const { return s_.empty(); }
    void setLength(int n) {
        if (n < 0) throwJavaException("StringIndexOutOfBoundsException", "setLength(%d)", n);
        s_.resize(static_cast<size_t>(n), '\0');
    }
    void ensureCapacity(int n) { if (n > 0) s_.reserve(static_cast<size_t>(n)); }

    StringBuilder& append(const String& v) { s_ += v.str(); return *this; }
    StringBuilder& append(const char* v) { if (v) s_ += v; else s_ += "null"; return *this; }
    StringBuilder& append(jchar c) { utf8Append(s_, c); return *this; }
    StringBuilder& append(char c) { s_.push_back(c); return *this; }
    StringBuilder& append(bool v) { s_ += v ? "true" : "false"; return *this; }
    StringBuilder& append(int v) { s_ += Integer::toString(v).str(); return *this; }
    StringBuilder& append(long v) { s_ += Long::toString(v).str(); return *this; }
    StringBuilder& append(float v) { s_ += Float::toString(v).str(); return *this; }
    StringBuilder& append(double v) { s_ += Double::toString(v).str(); return *this; }

    // Inline overload so `sb.append(a).append(b)` never re-wraps.
    StringBuilder& append(const StringBuilder& v) { s_ += v.s_; return *this; }

    StringBuilder& insert(int offset, const String& v);
    StringBuilder& setCharAt(int index, jchar c);
    jchar charAt(int index) const;
    String substring(int begin) const;
    String substring(int begin, int end) const;

    StringBuilder& reverse();
    void deleteCharAt(int index);
    void deleteRange(int start, int end);
    void replaceRange(int start, int end, const String& v);
    int indexOf(const String& v) const;

    void setEmpty() { s_.clear(); }

    String toString() const { return String(s_); }
    const std::string& str() const { return s_; }

private:
    std::string s_;
};

} // namespace spd
