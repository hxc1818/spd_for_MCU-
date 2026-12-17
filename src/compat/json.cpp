// SPD-MCU -- minimal JSON DOM: implementation of json.h.
//
// Contract lives in json.h (frozen). This file adds nothing to it:
//   * Type is {NUL,BOOL,NUMBER,STRING,ARRAY,OBJECT}; there is one NUMBER kind
//     and `integral_` distinguishes an integer spelling from a fractional one;
//   * every object mutation funnels through setMember() so index_ cannot drift;
//   * Value owns its children and is non-copyable (no copy ctor/assign here).
// No exceptions, no RTTI, no throw: parse() reports failure via ParseError.
#include "json.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cerrno>

namespace spd {
namespace json {

// ---------------------------------------------------------------------------
// Value: lifetime
// ---------------------------------------------------------------------------

Value::Value() : type_(Type::NUL) {}

Value::Value(Type t) : type_(t) {}

// Frees children without touching the type, so put()/push() can reuse a node
// after switching its type. Non-copyable by design: no copy ctor or copy
// assignment is defined here (they are = delete in the header).
void Value::clearContents() {
    for (Value* v : items_) delete v;
    items_.clear();
    for (Member& m : members_) delete m.val;
    members_.clear();
    index_.clear();
}

Value::~Value() { clearContents(); }

// ---------------------------------------------------------------------------
// Factories -- caller owns the returned pointer.
// ---------------------------------------------------------------------------

Value* Value::makeNull() { return new Value(Type::NUL); }

Value* Value::makeBool(bool v) {
    Value* n = new Value(Type::BOOL);
    n->b_ = v;
    return n;
}

Value* Value::makeInt(int64_t v) {
    Value* n = new Value(Type::NUMBER);
    n->integral_ = true;
    n->i_ = v;
    n->d_ = (double)v;
    return n;
}

Value* Value::makeDouble(double v) {
    Value* n = new Value(Type::NUMBER);
    n->integral_ = false;
    n->d_ = v;
    n->i_ = 0;
    return n;
}

Value* Value::makeString(const std::string& s) {
    Value* n = new Value(Type::STRING);
    n->s_ = s;
    return n;
}

Value* Value::makeArray() { return new Value(Type::ARRAY); }

Value* Value::makeObject() { return new Value(Type::OBJECT); }

// ---------------------------------------------------------------------------
// Scalar reads -- Java opt* semantics: a value of the wrong type reads as the
// zero of the requested type, never as an error and never by throwing.
// ---------------------------------------------------------------------------

bool Value::asBool() const { return type_ == Type::BOOL ? b_ : false; }

int64_t Value::asLong() const {
    if (type_ != Type::NUMBER) return 0;
    if (integral_) return i_;
    // Java's (long) cast of a double (Number.longValue(), optLong) truncates
    // toward zero, maps NaN to 0 and SATURATES at Long.MIN/MAX. The C++ cast is
    // truncating too, but out-of-range values are undefined behaviour there,
    // so the saturation bounds are spelled out: 2^63 is the first double at or
    // above Long.MAX_VALUE and -2^63 is exactly Long.MIN_VALUE.
    if (std::isnan(d_)) return 0;
    if (d_ >= 9223372036854775808.0) return 9223372036854775807LL;
    if (d_ <= -9223372036854775808.0) return (-9223372036854775807LL - 1);
    return (int64_t)d_;
}

double Value::asDouble() const {
    if (type_ != Type::NUMBER) return 0.0;
    return integral_ ? (double)i_ : d_;
}

// asString/asFloat are inline in json.h; asString returns s_, which is empty
// for every non-string node, and makeString is the only way to fill it.

// ---------------------------------------------------------------------------
// Object mutation. setMember is the ONLY writer of members_ and index_, so the
// two can never disagree. Callers (put*, find, parser) go through it.
// ---------------------------------------------------------------------------

void Value::setMember(const std::string& key, Value* v) {
    if (type_ != Type::OBJECT) {
        // Switching a scalar/array node into an object: drop what it held.
        clearContents();
        type_ = Type::OBJECT;
    }
    auto it = index_.find(key);
    if (it != index_.end()) {
        // Overwrite in place: org.json keeps the original insertion position.
        Member& m = members_[it->second];
        if (m.val != v) {
            delete m.val;
            m.val = v;
        }
        return;
    }
    size_t pos = members_.size();
    Member m;
    m.key = key;
    m.val = v;
    members_.push_back(m);
    index_[key] = pos;
}

void Value::put(const std::string& key, Value* v) { setMember(key, v); }

void Value::putBool(const std::string& key, bool v) { setMember(key, makeBool(v)); }

void Value::putInt(const std::string& key, int64_t v) { setMember(key, makeInt(v)); }

void Value::putDouble(const std::string& key, double v) { setMember(key, makeDouble(v)); }

void Value::putString(const std::string& key, const std::string& v) {
    setMember(key, makeString(v));
}

void Value::putNull(const std::string& key) { setMember(key, makeNull()); }

// ---------------------------------------------------------------------------
// Object reads
// ---------------------------------------------------------------------------

bool Value::has(const std::string& key) const {
    if (type_ != Type::OBJECT) return false;
    return index_.find(key) != index_.end();
}

// Bundle.contains(): true only for a key that exists AND holds JSON null.
bool Value::isMemberNull(const std::string& key) const {
    const Member* m = find(key);
    return m != nullptr && m->val != nullptr && m->val->isNull();
}

Member* Value::find(const std::string& key) {
    if (type_ != Type::OBJECT) return nullptr;
    auto it = index_.find(key);
    if (it == index_.end()) return nullptr;
    return &members_[it->second];
}

const Member* Value::find(const std::string& key) const {
    if (type_ != Type::OBJECT) return nullptr;
    auto it = index_.find(key);
    if (it == index_.end()) return nullptr;
    return &members_[it->second];
}

Value* Value::get(const std::string& key) const {
    const Member* m = find(key);
    return m == nullptr ? nullptr : m->val;
}

bool Value::remove(const std::string& key) {
    if (type_ != Type::OBJECT) return false;
    auto it = index_.find(key);
    if (it == index_.end()) return false;
    size_t pos = it->second;
    delete members_[pos].val;
    members_.erase(members_.begin() + (std::ptrdiff_t)pos);
    // Every member after the hole shifted down by one: rebuild the index from
    // pos onwards. O(n) with n = size - pos, and keeps it exact.
    index_.erase(it);
    for (size_t k = pos; k < members_.size(); ++k) index_[members_[k].key] = k;
    return true;
}

size_t Value::size() const { return type_ == Type::OBJECT ? members_.size() : 0; }

std::vector<std::string> Value::keys() const {
    std::vector<std::string> out;
    out.reserve(members_.size());
    for (const Member& m : members_) out.push_back(m.key);
    return out;
}

// ---------------------------------------------------------------------------
// Array mutation / reads
// ---------------------------------------------------------------------------

void Value::push(Value* v) {
    if (type_ != Type::ARRAY) {
        clearContents();
        type_ = Type::ARRAY;
    }
    items_.push_back(v);
}

void Value::pushInt(int64_t v) { push(makeInt(v)); }

void Value::pushDouble(double v) { push(makeDouble(v)); }

void Value::pushString(const std::string& v) { push(makeString(v)); }

Value* Value::at(size_t i) const { return i < items_.size() ? items_[i] : nullptr; }

// ---------------------------------------------------------------------------
// Number formatting: shortest decimal that reads back as the same value.
//
// std::to_chars is not available on every embedded libc we target, so we widen
// %.g precision until strtod() reproduces the exact bit pattern. 17 significant
// digits always suffice for a double and 9 for a float, so the loops are short.
// The bit comparison keeps -0.0 distinct from 0.0.
// ---------------------------------------------------------------------------

namespace {

bool doubleRoundTrips(const char* buf, double v) {
    double back = std::strtod(buf, nullptr);
    if (v == 0.0) return back == 0.0 && std::signbit(back) == std::signbit(v);
    return std::memcmp(&back, &v, sizeof(double)) == 0;
}

bool floatRoundTrips(const char* buf, float v) {
    float back = (float)std::strtod(buf, nullptr);
    if (v == 0.0f) return back == 0.0f && std::signbit(back) == std::signbit(v);
    return std::memcmp(&back, &v, sizeof(float)) == 0;
}

// %g flips to exponent notation as soon as the exponent does not fit the
// precision, so precision 1 prints 100.0 as "1e+02". Both spellings read back
// identically, but json.h promises the plain form ("100") and it is usually
// shorter for the magnitudes saves contain. Expand the exponent form and keep
// it only when it is no longer than the original.
std::string preferPlainSpelling(const std::string& s) {
    size_t e = s.find_first_of("eE");
    if (e == std::string::npos) return s;

    bool neg = false;
    size_t i = 0;
    if (i < e && (s[i] == '-' || s[i] == '+')) {
        neg = s[i] == '-';
        ++i;
    }
    std::string digits;
    for (; i < e; ++i) {
        if (s[i] != '.') digits.push_back(s[i]);
    }
    if (digits.empty()) return s;

    int exp = 0;
    bool expNeg = false;
    size_t j = e + 1;
    if (j < s.size() && (s[j] == '-' || s[j] == '+')) {
        expNeg = s[j] == '-';
        ++j;
    }
    for (; j < s.size() && s[j] >= '0' && s[j] <= '9'; ++j) {
        exp = exp * 10 + (s[j] - '0');
    }
    if (expNeg) exp = -exp;

    // digits * 10^exp, with the decimal point after the first digit.
    long long point = 1 + (long long)exp;
    std::string fixed;
    if (neg) fixed.push_back('-');
    if (point <= 0) {
        fixed += "0.";
        fixed.append((size_t)(-point), '0');
        fixed += digits;
    } else if ((size_t)point >= digits.size()) {
        fixed += digits;
        fixed.append((size_t)point - digits.size(), '0');
    } else {
        fixed.append(digits, 0, (size_t)point);
        fixed.push_back('.');
        fixed.append(digits, (size_t)point, std::string::npos);
    }
    return fixed.size() <= s.size() ? fixed : s;
}

}  // namespace

std::string formatDouble(double v) {
    if (std::isnan(v) || std::isinf(v)) return "null";  // JSON has no non-finite
    char buf[40];
    for (int p = 1; p <= 17; ++p) {
        std::snprintf(buf, sizeof(buf), "%.*g", p, v);
        if (doubleRoundTrips(buf, v)) return preferPlainSpelling(buf);
    }
    std::snprintf(buf, sizeof(buf), "%.17g", v);
    return preferPlainSpelling(buf);
}

std::string formatFloat(float v) {
    if (std::isnan(v) || std::isinf(v)) return "null";
    char buf[40];
    for (int p = 1; p <= 9; ++p) {
        std::snprintf(buf, sizeof(buf), "%.*g", p, (double)v);
        if (floatRoundTrips(buf, v)) return preferPlainSpelling(buf);
    }
    std::snprintf(buf, sizeof(buf), "%.9g", (double)v);
    return preferPlainSpelling(buf);
}

// ---------------------------------------------------------------------------
// Writer -- org.json's toString() shape. Compact: no spaces. Escaping follows
// org.json 20170516 (see docs/SAVES.md): '"', '\\', \b \f \n \r \t named, the
// HTML trio < > & as \u003c \u003e \u0026, any other C0 control as \u00XX,
// '/' left alone, DEL (0x7f) raw, bytes >= 0x80 emitted raw as UTF-8.
// ---------------------------------------------------------------------------

namespace {

void writeEscaped(std::string& out, const std::string& s) {
    static const char kHex[] = "0123456789abcdef";
    out.push_back('"');
    for (size_t k = 0; k < s.size(); ++k) {
        unsigned char c = (unsigned char)s[k];
        switch (c) {
            case '"':  out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\b': out += "\\b";  break;
            case '\f': out += "\\f";  break;
            case '\n': out += "\\n";  break;
            case '\r': out += "\\r";  break;
            case '\t': out += "\\t";  break;
            case '<':  out += "\\u003c"; break;
            case '>':  out += "\\u003e"; break;
            case '&':  out += "\\u0026"; break;
            default:
                if (c < 0x20) {
                    out += "\\u00";
                    out.push_back(kHex[(c >> 4) & 0xf]);
                    out.push_back(kHex[c & 0xf]);
                } else {
                    out.push_back((char)c);  // '/' , 0x7f and UTF-8 bytes: raw
                }
        }
    }
    out.push_back('"');
}

}  // namespace

void Value::dumpTo(std::string& out) const {
    switch (type_) {
        case Type::NUL: out += "null"; break;
        case Type::BOOL: out += b_ ? "true" : "false"; break;
        case Type::NUMBER:
            if (integral_) {
                char buf[24];
                std::snprintf(buf, sizeof(buf), "%lld", (long long)i_);
                out += buf;
            } else {
                out += formatDouble(d_);
            }
            break;
        case Type::STRING: writeEscaped(out, s_); break;
        case Type::ARRAY: {
            out.push_back('[');
            for (size_t k = 0; k < items_.size(); ++k) {
                if (k != 0) out.push_back(',');
                items_[k]->dumpTo(out);
            }
            out.push_back(']');
            break;
        }
        case Type::OBJECT: {
            out.push_back('{');
            for (size_t k = 0; k < members_.size(); ++k) {
                if (k != 0) out.push_back(',');
                writeEscaped(out, members_[k].key);
                out.push_back(':');
                members_[k].val->dumpTo(out);
            }
            out.push_back('}');
            break;
        }
    }
}

std::string Value::dump() const {
    std::string out;
    dumpTo(out);
    return out;
}

// ---------------------------------------------------------------------------
// Parser. Liberal by design -- see the contract in json.h. Never throws:
// returns nullptr and fills *err. No exceptions, no RTTI.
// ---------------------------------------------------------------------------

namespace {

struct Parser {
    const char* start = nullptr;  // first byte of the caller's buffer (for offsets)
    const char* p = nullptr;
    const char* end = nullptr;
    ParseError* err = nullptr;
    int depth = 0;

    bool fail(const char* msg) {
        if (err && err->message.empty()) {
            // Offset from the start of the input, never a negative difference:
            // p is always within [start, end].
            err->offset = start ? (size_t)(p - start) : 0;
            err->message = msg;
        }
        return false;
    }

    void skipWs() {
        for (;;) {
            while (p < end && (unsigned char)*p <= ' ') ++p;
            if (p + 1 < end && p[0] == '/' && p[1] == '/') {
                p += 2;
                while (p < end && *p != '\n') ++p;
                continue;
            }
            if (p + 1 < end && p[0] == '/' && p[1] == '*') {
                p += 2;
                while (p + 1 < end && !(p[0] == '*' && p[1] == '/')) ++p;
                p = (p + 1 < end) ? p + 2 : end;
                continue;
            }
            break;
        }
    }

    bool value(Value** out);
    bool str(std::string* outS, bool allowUnquoted);
    bool number(Value** out);
    bool hex4(unsigned* outU);
    bool array(Value** out);
    bool object(Value** out);
};

static void appendUtf8(std::string& s, unsigned cp) {
    if (cp <= 0x7f) {
        s.push_back((char)cp);
    } else if (cp <= 0x7ff) {
        s.push_back((char)(0xc0 | (cp >> 6)));
        s.push_back((char)(0x80 | (cp & 0x3f)));
    } else if (cp <= 0xffff) {
        s.push_back((char)(0xe0 | (cp >> 12)));
        s.push_back((char)(0x80 | ((cp >> 6) & 0x3f)));
        s.push_back((char)(0x80 | (cp & 0x3f)));
    } else {
        s.push_back((char)(0xf0 | (cp >> 18)));
        s.push_back((char)(0x80 | ((cp >> 12) & 0x3f)));
        s.push_back((char)(0x80 | ((cp >> 6) & 0x3f)));
        s.push_back((char)(0x80 | (cp & 0x3f)));
    }
}

bool Parser::hex4(unsigned* outU) {
    if (end - p < 4) return fail("truncated \\u escape");
    unsigned v = 0;
    for (int i = 0; i < 4; ++i) {
        char c = p[i];
        v <<= 4;
        if (c >= '0' && c <= '9') v |= (unsigned)(c - '0');
        else if (c >= 'a' && c <= 'f') v |= (unsigned)(c - 'a' + 10);
        else if (c >= 'A' && c <= 'F') v |= (unsigned)(c - 'A' + 10);
        else return fail("bad hex digit in \\u escape");
    }
    p += 4;
    *outU = v;
    return true;
}

bool Parser::str(std::string* outS, bool allowUnquoted) {
    outS->clear();
    if (p < end && (*p == '\'' || *p == '"')) {
        char quote = *p++;
        for (;;) {
            if (p >= end) return fail("unterminated string");
            char c = *p++;
            if (c == quote) return true;
            if (c != '\\') { outS->push_back(c); continue; }
            if (p >= end) return fail("trailing backslash");
            char e = *p++;
            switch (e) {
                case '"':  outS->push_back('"');  break;
                case '\'': outS->push_back('\''); break;
                case '\\': outS->push_back('\\'); break;
                case '/':  outS->push_back('/');  break;
                case 'b':  outS->push_back('\b'); break;
                case 'f':  outS->push_back('\f'); break;
                case 'n':  outS->push_back('\n'); break;
                case 'r':  outS->push_back('\r'); break;
                case 't':  outS->push_back('\t'); break;
                case 'u': {
                    unsigned cp;
                    if (!hex4(&cp)) return false;
                    if (cp >= 0xd800 && cp <= 0xdbff && end - p >= 6 &&
                        p[0] == '\\' && p[1] == 'u') {
                        const char* save = p;
                        p += 2;
                        unsigned lo;
                        if (hex4(&lo) && lo >= 0xdc00 && lo <= 0xdfff) {
                            cp = 0x10000u + ((cp - 0xd800u) << 10) + (lo - 0xdc00u);
                        } else {
                            p = save;
                        }
                    }
                    appendUtf8(*outS, cp);
                    break;
                }
                default:
                    outS->push_back(e);
                    break;
            }
        }
    }

    if (!allowUnquoted) return fail("expected a quoted string");

    const char* start = p;
    while (p < end && *p != ':' && *p != ',' && *p != '}' && *p != ']' &&
           (unsigned char)*p > ' ') {
        ++p;
    }
    if (p == start) return fail("expected a value");
    outS->assign(start, (size_t)(p - start));
    return true;
}

bool Parser::number(Value** out) {
    const char* start = p;
    if (p < end && (*p == '-' || *p == '+')) ++p;
    bool digit = false, dot = false, exp = false;
    while (p < end) {
        char c = *p;
        if (c >= '0' && c <= '9') { digit = true; ++p; }
        else if (c == '.' && !dot && !exp) { dot = true; ++p; }
        else if ((c == 'e' || c == 'E') && !exp && digit) {
            exp = true; ++p;
            if (p < end && (*p == '-' || *p == '+')) ++p;
        } else break;
    }
    if (!digit) return fail("expected a number");

    std::string lex(start, (size_t)(p - start));
    // org.json 20170516 special-cases the exact lexeme "-0" as a Double,
    // preserving the sign bit of negative zero. Route it to strtod before the
    // integer path so Java -> C++ save loads keep -0.0f bit-exact.
    if (lex == "-0") {
        *out = Value::makeDouble(-0.0);
        return true;
    }
    if (!dot && !exp) {
        errno = 0;
        long long v = std::strtoll(lex.c_str(), nullptr, 10);
        if (errno != ERANGE) {
            *out = Value::makeInt((int64_t)v);
            return true;
        }
    }
    *out = Value::makeDouble(std::strtod(lex.c_str(), nullptr));
    return true;
}

bool Parser::array(Value** out) {
    if (++depth > 200) return fail("nesting too deep");
    ++p;
    Value* arr = Value::makeArray();
    skipWs();
    if (p < end && *p == ']') { ++p; --depth; *out = arr; return true; }
    for (;;) {
        skipWs();
        Value* item = nullptr;
        if (!value(&item)) { delete arr; return false; }
        arr->push(item);
        skipWs();
        if (p >= end) { delete arr; return fail("unterminated array"); }
        if (*p == ',') {
            ++p;
            skipWs();
            if (p < end && *p == ']') { ++p; --depth; *out = arr; return true; }
            continue;
        }
        if (*p == ']') { ++p; --depth; *out = arr; return true; }
        delete arr;
        return fail("expected ',' or ']' in array");
    }
}

bool Parser::object(Value** out) {
    if (++depth > 200) return fail("nesting too deep");
    ++p;
    Value* obj = Value::makeObject();
    skipWs();
    if (p < end && *p == '}') { ++p; --depth; *out = obj; return true; }
    for (;;) {
        skipWs();
        std::string key;
        if (!str(&key, true)) { delete obj; return false; }
        skipWs();
        if (p >= end || *p != ':') {
            delete obj;
            return fail("expected ':' after object key");
        }
        ++p;
        skipWs();
        Value* v = nullptr;
        if (!value(&v)) { delete obj; return false; }
        obj->put(key, v);   // duplicate keys: last wins, first position kept
        skipWs();
        if (p >= end) { delete obj; return fail("unterminated object"); }
        if (*p == ',') {
            ++p;
            skipWs();
            if (p < end && *p == '}') { ++p; --depth; *out = obj; return true; }
            continue;
        }
        if (*p == '}') { ++p; --depth; *out = obj; return true; }
        delete obj;
        return fail("expected ',' or '}' in object");
    }
}

bool Parser::value(Value** out) {
    if (p >= end) return fail("unexpected end of input");
    char c = *p;
    if (c == '{') return object(out);
    if (c == '[') return array(out);
    if (c == '"' || c == '\'') {
        std::string s;
        if (!str(&s, false)) return false;
        *out = Value::makeString(s);
        return true;
    }
    if ((c >= '0' && c <= '9') || c == '-' || c == '+' || c == '.') {
        return number(out);
    }
    if (end - p >= 4 && std::strncmp(p, "true", 4) == 0) {
        p += 4; *out = Value::makeBool(true); return true;
    }
    if (end - p >= 5 && std::strncmp(p, "false", 5) == 0) {
        p += 5; *out = Value::makeBool(false); return true;
    }
    if (end - p >= 4 && std::strncmp(p, "null", 4) == 0) {
        p += 4; *out = Value::makeNull(); return true;
    }
    return fail("unrecognised value");
}

}  // anonymous namespace

Value* parse(const char* text, size_t len, ParseError* err) {
    if (err) { err->offset = 0; err->message.clear(); }
    if (!text) {
        if (err) err->message = "null input";
        return nullptr;
    }
    const char* start = text;
    if (len >= 3 && (unsigned char)start[0] == 0xef &&
        (unsigned char)start[1] == 0xbb && (unsigned char)start[2] == 0xbf) {
        start += 3;
        len -= 3;
    }
    Parser ps;
    ps.start = text;
    ps.p = start;
    ps.end = start + len;
    ps.err = err;
    ps.skipWs();
    if (ps.p >= ps.end) {
        if (err) err->message = "empty input";
        return nullptr;
    }
    Value* v = nullptr;
    if (!ps.value(&v)) return nullptr;
    ps.skipWs();
    if (ps.p != ps.end) {
        if (err && err->message.empty()) {
            err->offset = (size_t)(ps.p - text);
            err->message = "trailing data after JSON value";
        }
        delete v;
        return nullptr;
    }
    return v;
}

Value* parse(const std::string& text, ParseError* err) {
    return parse(text.data(), text.size(), err);
}

}  // namespace json
}  // namespace spd
