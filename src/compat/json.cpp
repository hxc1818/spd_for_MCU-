#include "json.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace spd {
namespace json {

// ---------------------------------------------------------------------------
// Value
// ---------------------------------------------------------------------------

Value::Value() : type_(Type::Null) {}
Value::Value(Type t) : type_(t) {}

void Value::freeContents() {
    for (Value* v : items_) delete v;
    items_.clear();
    for (Member& m : members_) delete m.val;
    members_.clear();
}

Value::~Value() { freeContents(); }

Value::Value(const Value& o) : type_(Type::Null) { *this = o; }

Value& Value::operator=(const Value& o) {
    if (this == &o) return *this;
    freeContents();
    type_ = o.type_;
    b_ = o.b_;
    i_ = o.i_;
    d_ = o.d_;
    s_ = o.s_;
    items_.reserve(o.items_.size());
    for (Value* v : o.items_) items_.push_back(new Value(*v));
    members_.reserve(o.members_.size());
    for (const Member& m : o.members_) {
        Member c;
        c.key = m.key;
        c.val = new Value(*m.val);
        members_.push_back(c);
    }
    return *this;
}

// Java optLong(): a value that cannot be read as a long yields 0, and a
// fractional double truncates toward zero. Matches org.json's coerce path.
int64_t Value::asLong() const {
    switch (type_) {
        case Type::Int:   return i_;
        case Type::Float: return (int64_t)d_;  // C++ truncates toward zero too
        case Type::Bool:  return b_ ? 1 : 0;
        case Type::String: {
            if (s_.empty()) return 0;
            char* end = nullptr;
            long long v = std::strtoll(s_.c_str(), &end, 10);
            if (end == s_.c_str()) return 0;
            return (int64_t)v;
        }
        default: return 0;
    }
}

double Value::asDouble() const {
    switch (type_) {
        case Type::Int:   return (double)i_;
        case Type::Float: return d_;
        case Type::Bool:  return b_ ? 1.0 : 0.0;
        case Type::String: {
            if (s_.empty()) return 0.0;
            char* end = nullptr;
            double v = std::strtod(s_.c_str(), &end);
            if (end == s_.c_str()) return 0.0;
            return v;
        }
        default: return 0.0;
    }
}

int Value::objIndex(const std::string& key) const {
    for (size_t k = 0; k < members_.size(); ++k)
        if (members_[k].key == key) return (int)k;
    return -1;
}

void Value::put(const std::string& key, Value* v) {
    int idx = objIndex(key);
    if (idx >= 0) {          // duplicate key: replace in place, keep position
        delete members_[(size_t)idx].val;
        members_[(size_t)idx].val = v;
        return;
    }
    if (type_ != Type::Object) { freeContents(); type_ = Type::Object; }
    Member m;
    m.key = key;
    m.val = v;
    members_.push_back(m);
}

void Value::putBool(const std::string& key, bool v) {
    Value* n = new Value(Type::Bool);
    n->b_ = v;
    put(key, n);
}
void Value::putInt(const std::string& key, int64_t v) {
    Value* n = new Value(Type::Int);
    n->i_ = v;
    put(key, n);
}
void Value::putFloat(const std::string& key, float v) {
    Value* n = new Value(Type::Float);
    n->d_ = (double)v;
    put(key, n);
}
void Value::putDouble(const std::string& key, double v) {
    Value* n = new Value(Type::Float);
    n->d_ = v;
    put(key, n);
}
void Value::putString(const std::string& key, const std::string& v) {
    Value* n = new Value(Type::String);
    n->s_ = v;
    put(key, n);
}
void Value::putNull(const std::string& key) { put(key, new Value(Type::Null)); }

bool Value::has(const std::string& key) const { return objIndex(key) >= 0; }

bool Value::isMemberNull(const std::string& key) const {
    int idx = objIndex(key);
    return idx >= 0 && members_[(size_t)idx].val->isNull();
}

Value* Value::find(const std::string& key) const {
    int idx = objIndex(key);
    return idx < 0 ? nullptr : members_[(size_t)idx].val;
}

bool Value::remove(const std::string& key) {
    int idx = objIndex(key);
    if (idx < 0) return false;
    delete members_[(size_t)idx].val;
    members_.erase(members_.begin() + idx);
    return true;
}

size_t Value::size() const { return type_ == Type::Object ? members_.size() : 0; }

std::vector<std::string> Value::keys() const {
    std::vector<std::string> out;
    out.reserve(members_.size());
    for (const Member& m : members_) out.push_back(m.key);
    return out;
}

void Value::push(Value* v) {
    if (type_ != Type::Array) { freeContents(); type_ = Type::Array; }
    items_.push_back(v);
}
void Value::pushInt(int64_t v) {
    Value* n = new Value(Type::Int);
    n->i_ = v;
    push(n);
}
void Value::pushFloat(float v) {
    Value* n = new Value(Type::Float);
    n->d_ = (double)v;
    push(n);
}
void Value::pushString(const std::string& v) {
    Value* n = new Value(Type::String);
    n->s_ = v;
    push(n);
}
Value* Value::at(size_t i) const {
    return i < items_.size() ? items_[i] : nullptr;
}

}  // namespace json
}  // namespace spd
// Part 2 of json.cpp: number formatting, the writer, and the liberal parser.
// Split across two translation units in the same module for readability.
#include "json.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace spd {
namespace json {

// ---------------------------------------------------------------------------
// Number formatting
//
// We want the shortest decimal string that reads back as the exact same value.
// Rather than relying on std::to_chars (absent from many embedded libcs), we
// try increasing %g precision until strtod() round-trips. 17 significant digits
// always suffice for a double, 9 for a float, so the loop is bounded and cheap.
// ---------------------------------------------------------------------------
static bool gRoundTrips(const char* buf, double v) {
    double back = std::strtod(buf, nullptr);
    if (std::isnan(v)) return std::isnan(back);
    // Compare bit patterns so -0.0 and 0.0 stay distinct.
    return std::memcmp(&back, &v, sizeof(double)) == 0;
}

std::string formatDouble(double v) {
    if (std::isnan(v) || std::isinf(v)) return "null";  // JSON has no non-finite
    char buf[40];
    for (int p = 1; p <= 17; ++p) {
        std::snprintf(buf, sizeof(buf), "%.*g", p, v);
        if (gRoundTrips(buf, v)) return std::string(buf);
    }
    std::snprintf(buf, sizeof(buf), "%.17g", v);
    return std::string(buf);
}

std::string formatFloat(float v) {
    if (std::isnan(v) || std::isinf(v)) return "null";
    char buf[40];
    double dv = (double)v;
    for (int p = 1; p <= 9; ++p) {
        std::snprintf(buf, sizeof(buf), "%.*g", p, dv);
        // Round-trip through float, not double: a float field must survive as a
        // float. Bit-compare to keep -0.0f distinct.
        float back = (float)std::strtod(buf, nullptr);
        if (std::memcmp(&back, &v, sizeof(float)) == 0) return std::string(buf);
    }
    std::snprintf(buf, sizeof(buf), "%.9g", dv);
    return std::string(buf);
}

// ---------------------------------------------------------------------------
// Writer -- byte-compatible with org.json's toString() for structure, per
// board #8 we keep org.json's escaping style because it costs nothing.
// ---------------------------------------------------------------------------
static void writeEscaped(std::string& out, const std::string& s) {
    out.push_back('"');
    for (unsigned char c : s) {
        switch (c) {
            case '"':  out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\b': out += "\\b";  break;
            case '\f': out += "\\f";  break;
            case '\n': out += "\\n";  break;
            case '\r': out += "\\r";  break;
            case '\t': out += "\\t";  break;
            // org.json additionally escapes the HTML-sensitive trio, and any
            // other C0 control. Bytes >= 0x80 are emitted raw as UTF-8.
            case '<':  out += "\\u003c"; break;
            case '>':  out += "\\u003e"; break;
            case '&':  out += "\\u0026"; break;
            default:
                if (c < 0x20) {
                    char esc[8];
                    std::snprintf(esc, sizeof(esc), "\\u%04x", (unsigned)c);
                    out += esc;
                } else {
                    out.push_back((char)c);
                }
        }
    }
    out.push_back('"');
}

void Value::dumpTo(std::string& out) const {
    switch (type_) {
        case Type::Null:   out += "null"; break;
        case Type::Bool:   out += b_ ? "true" : "false"; break;
        case Type::Int: {
            char buf[24];
            std::snprintf(buf, sizeof(buf), "%lld", (long long)i_);
            out += buf;
            break;
        }
        case Type::Float:  out += formatDouble(d_); break;
        case Type::String: writeEscaped(out, s_); break;
        case Type::Array: {
            out.push_back('[');
            for (size_t k = 0; k < items_.size(); ++k) {
                if (k) out.push_back(',');
                items_[k]->dumpTo(out);
            }
            out.push_back(']');
            break;
        }
        case Type::Object: {
            out.push_back('{');
            for (size_t k = 0; k < members_.size(); ++k) {
                if (k) out.push_back(',');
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

}  // namespace json
}  // namespace spd

