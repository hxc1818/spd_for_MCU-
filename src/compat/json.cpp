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

namespace spd {
namespace json {

namespace {

// Decimal digit count for an integer spelling, used only to decide how many
// bytes a number token may occupy.
bool isDigitChar(char c) { return c >= '0' && c <= '9'; }

}  // namespace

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
    // C++ casts truncate toward zero, which is what Java's (long) cast and
    // optLong() do; NaN/Inf are undefined in both, so guard them to 0.
    if (std::isnan(d_) || std::isinf(d_)) return 0;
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
