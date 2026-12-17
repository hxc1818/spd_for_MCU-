// SPD-MCU -- port of com.watabou.utils.Bundle (SPD 4.0.3): implementation.
//
// The header (compat/Bundle.h) is the frozen contract; this file adds no
// public declarations. Two structural notes:
//
//   * The class registry and the alias map are function-local statics, so the
//     static-initialisation order fiasco cannot reach them: any TU registering
//     a class at static-init time funnels through registerClassWithFactory(),
//     which touches registry() first. Names are COPIED into the registry and
//     Class::name points at the owned copy, so a caller may pass anything
//     (though the generated table and SPD_REGISTER_CLASS pass literals).
//
//   * json::Value is non-copyable, so every "copy a tree" operation goes
//     through the file-local cloneValue(). There is exactly one clone
//     implementation in the port; if you need to duplicate a tree, use it.
//
// Fatal-versus-forgiving policy (mirrors Bundle.h, details in docs/SAVES.md):
//   - reads via member(): missing key, null root or JSON-null member all read
//     as the zero of the requested type (org.json opt* behaviour; more
//     forgiving than Java, which NPEs on a null `data` -- never changes
//     meaning);
//   - writes via mutableRoot(): a null root is lazily created;
//   - get(): missing or unregistered __className is FATAL (Java reported and
//     returned null, which let saves load with objects silently missing);
//   - read(): malformed input returns false and reports, never fatal.
#include "compat/Bundle.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <unordered_map>

#include "compat/compat.h"
#include "compat/gzip.h"

namespace spd {

const char* const Bundle::DEFAULT_KEY = "key";
const char* const Bundle::CLASS_NAME = "__className";

// ---------------------------------------------------------------------------
// Deep copy. json::Value owns its children and is non-copyable by design, so
// this is the port's single tree-cloning routine.
// ---------------------------------------------------------------------------

namespace {

json::Value* cloneValue(const json::Value& v) {
    switch (v.type()) {
        case json::Value::Type::NUL:
            return json::Value::makeNull();
        case json::Value::Type::BOOL:
            return json::Value::makeBool(v.asBool());
        case json::Value::Type::NUMBER:
            // isIntegral() decides the spelling on the way back out, so the
            // clone must preserve it exactly.
            if (v.isIntegral()) return json::Value::makeInt(v.asLong());
            return json::Value::makeDouble(v.asDouble());
        case json::Value::Type::STRING:
            return json::Value::makeString(v.asString());
        case json::Value::Type::ARRAY: {
            json::Value* out = json::Value::makeArray();
            for (const json::Value* item : v.items()) out->push(cloneValue(*item));
            return out;
        }
        case json::Value::Type::OBJECT: {
            // put() replays insertion order, which is the order the save
            // format pins (org.json's HashMap order is not reproducible).
            json::Value* out = json::Value::makeObject();
            for (const json::Member& m : v.members()) {
                out->put(m.key, cloneValue(*m.val));
            }
            return out;
        }
    }
    return json::Value::makeNull();  // not reached; every Type is handled above
}

// ---------------------------------------------------------------------------
// Java numeric coercion helpers. org.json's getters do not simply fail on a
// wrong type: getInt/getLong/getBoolean/getDouble first try Number/Boolean
// casts and then a String parse before throwing, and the Number cast has
// Java-specific edge cases (saturating double->int casts, low-32-bit long
// narrowing). These helpers are that behaviour, once.
// ---------------------------------------------------------------------------

// Java (int) cast of a long: keep the low 32 bits. The double conversion is
// well-defined; a direct int32_t cast of an out-of-range int64_t would be
// implementation-defined before C++20.
int narrowLongToInt(int64_t v) {
    uint64_t u = static_cast<uint64_t>(v);
    return static_cast<int>(static_cast<int32_t>(static_cast<uint32_t>(u)));
}

// Java (int) cast of a double: NaN -> 0, saturates at Integer.MIN/MAX.
int javaDoubleToInt(double d) {
    if (std::isnan(d)) return 0;
    if (d >= 2147483647.0) return 2147483647;
    if (d <= -2147483648.0) return -2147483647 - 1;
    return static_cast<int>(d);
}

// Java (long) cast of a double: NaN -> 0, saturates at Long.MIN/MAX.
// 2^63 is the first double at or above Long.MAX_VALUE, and -2^63 is exactly
// Long.MIN_VALUE, so the comparisons below are the true saturation bounds.
int64_t javaDoubleToLong(double d) {
    if (std::isnan(d)) return 0;
    if (d >= 9223372036854775808.0) return 9223372036854775807LL;
    if (d <= -9223372036854775808.0) return (-9223372036854775807LL - 1);
    return static_cast<int64_t>(d);
}

int numberToInt(const json::Value& v) {
    return v.isIntegral() ? narrowLongToInt(v.asLong()) : javaDoubleToInt(v.asDouble());
}

int64_t numberToLong(const json::Value& v) {
    return v.isIntegral() ? v.asLong() : javaDoubleToLong(v.asDouble());
}

// Integer.parseInt: optional sign, digits only, whole string, int32 range.
bool parseJavaInt(const std::string& s, int* out) {
    if (s.empty()) return false;
    size_t i = (s[0] == '-' || s[0] == '+') ? 1 : 0;
    if (i >= s.size()) return false;
    long long acc = 0;
    bool neg = s[0] == '-';
    for (; i < s.size(); ++i) {
        char c = s[i];
        if (c < '0' || c > '9') return false;
        acc = acc * 10 + (c - '0');
        if (acc > 4294967296LL) return false;  // early out; bounds checked below
    }
    long long signedAcc = neg ? -acc : acc;
    if (signedAcc < (-2147483647LL - 1) || signedAcc > 2147483647LL) return false;
    *out = static_cast<int>(signedAcc);
    return true;
}

// Long.parseLong: same grammar, int64 range.
bool parseJavaLong(const std::string& s, int64_t* out) {
    if (s.empty()) return false;
    size_t i = (s[0] == '-' || s[0] == '+') ? 1 : 0;
    if (i >= s.size()) return false;
    unsigned long long acc = 0;
    bool neg = s[0] == '-';
    for (; i < s.size(); ++i) {
        char c = s[i];
        if (c < '0' || c > '9') return false;
        unsigned long long digit = (unsigned long long)(c - '0');
        // Long.MIN_VALUE is the one value whose magnitude is 2^63; accept it
        // exactly, reject everything past it.
        if (acc > 1844674407370955161ULL ||
            (acc == 1844674407370955161ULL && digit > 5ULL)) return false;
        acc = acc * 10 + digit;
        if (i + 1 < s.size() && acc > (9223372036854775807ULL - digit) / 10ULL + 1ULL)
            return false;  // will overflow on the next digit
    }
    if (neg) {
        if (acc > 9223372036854775808ULL) return false;
        *out = acc == 9223372036854775808ULL ? (-9223372036854775807LL - 1)
                                             : -static_cast<int64_t>(acc);
    } else {
        if (acc > 9223372036854775807ULL) return false;
        *out = static_cast<int64_t>(acc);
    }
    return true;
}

// Java String.trim: strips every char <= ' ' (U+0020) from both ends.
std::string trimJavaSpace(const std::string& s) {
    size_t begin = 0, end = s.size();
    while (begin < end && (unsigned char)s[begin] <= ' ') ++begin;
    while (end > begin && (unsigned char)s[end - 1] <= ' ') --end;
    return s.substr(begin, end - begin);
}

// Double.parseDouble. strtod does the numeric core (and is correctly rounded
// on every target we build for), but Java's grammar differs around it:
//   * whitespace is trimmed first (strtod would also skip leading blanks, but
//     not trailing ones);
//   * the exact names "NaN", "Infinity" and "-Infinity" are accepted (with a
//     leading '+' too), and nothing else alphabetic is: strtod would accept
//     lowercase "nan"/"inf" as well;
//   * the numeric forms accept one trailing float/double suffix, f F d or D;
//   * a hexadecimal float needs the binary exponent ("0x1p3"): strtod accepts
//     "0x10" as 16.0, Java rejects it.
// The first character must be a digit or '.', which keeps strtod away from its
// "nan"/"inf(inity)" spellings after the two exact names were handled.
bool parseJavaDouble(const std::string& raw, double* out) {
    const std::string s = trimJavaSpace(raw);
    if (s.empty()) return false;
    const size_t first = (s[0] == '-' || s[0] == '+') ? 1 : 0;
    const std::string body = s.substr(first);
    if (body == "NaN") {
        *out = std::nan("");
        return true;
    }
    if (body == "Infinity") {
        *out = (s[0] == '-') ? -HUGE_VAL : HUGE_VAL;
        return true;
    }
    if (body.empty()) return false;
    const char c0 = body[0];
    if ((c0 < '0' || c0 > '9') && c0 != '.') return false;

    const char* const begin = s.c_str();
    char* end = nullptr;
    const double d = std::strtod(begin, &end);
    if (end == begin) return false;
    if ((*end == 'f' || *end == 'F' || *end == 'd' || *end == 'D') &&
        end[1] == '\0') {
        ++end;
    }
    if (*end != '\0') return false;

    const char* num = begin;
    if (*num == '-' || *num == '+') ++num;
    if (num[0] == '0' && (num[1] == 'x' || num[1] == 'X')) {
        bool hasBinaryExponent = false;
        for (const char* q = num + 2; q < end; ++q) {
            if (*q == 'p' || *q == 'P') { hasBinaryExponent = true; break; }
        }
        if (!hasBinaryExponent) return false;
    }
    *out = d;
    return true;
}

bool equalsIgnoreCase(const std::string& a, const char* b) {
    size_t n = 0;
    for (; b[n] != '\0'; ++n) {
        if (n >= a.size()) return false;
        char x = a[n];
        char y = b[n];
        if (x >= 'A' && x <= 'Z') x = (char)(x - 'A' + 'a');
        if (y >= 'A' && y <= 'Z') y = (char)(y - 'A' + 'a');
        if (x != y) return false;
    }
    return n == a.size();
}

// org.json getBoolean: Boolean, else the strings "true"/"false"
// (case-insensitive), else a throw (so optBoolean's caller sees false).
bool javaBoolValue(const json::Value& v) {
    if (v.isBool()) return v.asBool();
    if (v.isString()) {
        if (equalsIgnoreCase(v.asString(), "true")) return true;
        if (equalsIgnoreCase(v.asString(), "false")) return false;
    }
    return false;
}

// Java's String.replace(CharSequence, CharSequence): every occurrence.
void replaceAll(std::string& s, const char* from, const char* to) {
    size_t fromLen = std::strlen(from);
    if (fromLen == 0) return;
    size_t toLen = std::strlen(to);
    size_t pos = 0;
    for (;;) {
        size_t hit = s.find(from, pos);
        if (hit == std::string::npos) return;
        s.replace(hit, fromLen, to, toLen);
        pos = hit + toLen;
    }
}

}  // namespace

// ---------------------------------------------------------------------------
// Registry: function-local statics (see the file comment). Each entry owns
// its name so Class::name can point into it, and entries are heap-stable so
// findClass() may hand out pointers that stay valid forever.
// ---------------------------------------------------------------------------

namespace {

struct RegistryEntry {
    std::string name;  // owned bytes; cls.name points at these
    Class cls;
};

struct Registry {
    std::vector<std::unique_ptr<RegistryEntry>> entries;
    std::unordered_map<std::string, size_t> index;
};

Registry& registry() {
    static Registry r;
    return r;
}

std::unordered_map<std::string, std::string>& aliasMap() {
    // alias -> live Java name, exactly like Java's
    // `aliases.put(alias, cl.getName())`.
    static std::unordered_map<std::string, std::string> m;
    return m;
}

}  // namespace

// Defined in the generated table
// (src/compat/bundle_class_registry.generated.cpp).
// registeredClassCount() references it so the linker keeps that object file:
// a static library drops archive members nobody references, and the
// registrations live at static-init time in it.
namespace gen {
int bundleRegistryLinkAnchor();
}  // namespace gen

void registerClass(const Class& cls) {
    registerClassWithFactory(cls.name, cls.factory);
}

bool registerClassWithFactory(const char* javaName, Bundlable* (*factory)()) {
    if (!javaName || !javaName[0]) {
        javaLog("spd::registerClass: refusing to register an empty class name");
        return false;
    }
    Registry& r = registry();
    if (r.index.find(javaName) != r.index.end()) {
        // Duplicate: keep the first. Registration order between translation
        // units is unspecified, so a "last wins" policy would make the
        // outcome depend on the link order. Loud no-op instead.
        javaLog("spd::registerClass: duplicate registration for '%s' ignored",
                javaName);
        return false;
    }
    std::unique_ptr<RegistryEntry> e(new RegistryEntry);
    e->name = javaName;
    e->cls.name = e->name.c_str();
    e->cls.factory = factory;
    r.index[e->name] = r.entries.size();
    r.entries.push_back(std::move(e));
    return true;
}

void clearClassRegistryForTest() {
    registry().entries.clear();
    registry().index.clear();
}

size_t registeredClassCount() {
    // Pulls the generated registry TU into the link (see gen:: above).
    (void)gen::bundleRegistryLinkAnchor();
    return registry().entries.size();
}

Class* findClass(const char* javaName) {
    if (!javaName) return nullptr;
    std::string resolved = javaName;
    auto alias = aliasMap().find(resolved);
    if (alias != aliasMap().end()) resolved = alias->second;
    Registry& r = registry();
    auto it = r.index.find(resolved);
    if (it == r.index.end()) return nullptr;
    return &r.entries[it->second]->cls;
}

Bundlable* newInstance(const char* javaName) {
    Class* cls = findClass(javaName);
    if (!cls) return nullptr;
    if (!cls->factory) {
        javaLog("spd::newInstance: '%s' has no factory", javaName);
        return nullptr;
    }
    return cls->factory();
}

// ---------------------------------------------------------------------------
// The private restore path, Java's `private Bundlable get()`. It is
// file-local because Bundle.h (frozen) mentions Bundle::getBundlable in a
// comment but declares no such method; the public wrappers are get() and
// getCollection().
//
// Fatal here -- never a silent null -- for the two cases Java reported and
// returned null for: a member without __className at all, and a name that is
// not registered. A save that loads with objects missing is the undiagnosable
// failure mode; an abort with the offending name is the diagnosable one.
// ---------------------------------------------------------------------------

namespace {

Bundlable* restoreBundlable(Bundle& b) {
    if (b.isNull()) return nullptr;  // Java: `if (data == null) return null;`

    std::string clName = b.getString(Bundle::CLASS_NAME);
    if (clName.empty()) {
        // Name the keys so an empty sub-bundle is distinguishable from one
        // written by a mismatched writer.
        std::string keys;
        for (const std::string& k : b.getKeys()) {
            if (!keys.empty()) keys += ',';
            if (keys.size() > 96) { keys += "..."; break; }
            keys += k;
        }
        throwJavaException("ClassNotFoundException",
                           "Bundle::get(): member has no __className "
                           "(member keys: [%s])",
                           keys.c_str());
    }

    Class* cls = findClass(clName.c_str());  // resolves aliases
    if (!cls) {
        throwJavaException("ClassNotFoundException",
                           "Bundle::get(): __className '%s' is not a "
                           "registered Bundlable class",
                           clName.c_str());
    }

    Bundlable* object = cls->factory ? cls->factory() : nullptr;
    if (!object) {
        // Mirrors Java: newInstance failed (reported there), so restore fails
        // and the caller skips. In this port a factory that returns null is
        // a deliberate "cannot construct" and stays non-fatal.
        javaLog("Bundle::get(): factory for '%s' returned null", clName.c_str());
        return nullptr;
    }
    object->restoreFromBundle(b);
    return object;
}

}  // namespace

// ---------------------------------------------------------------------------
// Lifecycle
// ---------------------------------------------------------------------------

Bundle::Bundle() : root_(json::Value::makeObject()) {}

Bundle::Bundle(json::Value* adopt) : root_(adopt) {}

Bundle::~Bundle() { delete root_; }

Bundle::Bundle(const Bundle& other)
    : root_(other.root_ ? cloneValue(*other.root_) : nullptr) {}

Bundle& Bundle::operator=(const Bundle& other) {
    if (this != &other) {
        json::Value* cloned = other.root_ ? cloneValue(*other.root_) : nullptr;
        delete root_;
        root_ = cloned;
    }
    return *this;
}

json::Value* Bundle::member(const char* key) const {
    if (!root_) return nullptr;
    json::Value* v = root_->get(key);
    if (!v || v->isNull()) return nullptr;
    return v;
}

json::Value* Bundle::mutableRoot() {
    if (!root_) root_ = json::Value::makeObject();
    return root_;
}

void Bundle::setJsonValue(json::Value* v) {
    delete root_;
    root_ = v;
}

// ---------------------------------------------------------------------------
// Simple queries
// ---------------------------------------------------------------------------

std::string Bundle::toString() const {
    // Java: data.toString() -- an NPE when data is null.
    if (!root_) {
        throwJavaException("NullPointerException",
                            "Bundle::toString() on a null bundle");
    }
    return root_->dump();
}

bool Bundle::contains(const char* key) const {
    if (!root_) return false;  // Java: !isNull() && ...
    // org.json isNull(key) is true when the key is ABSENT as well as when it
    // maps to null, so contains() == present && not-null.
    return root_->has(key) && !root_->isMemberNull(key);
}

bool Bundle::remove(const char* key) {
    // Java: data.remove(key) -- an NPE when data is null.
    if (!root_) {
        throwJavaException("NullPointerException",
                           "Bundle::remove(%s) on a null bundle", key ? key : "(null)");
    }
    return root_->remove(key);
}

std::vector<std::string> Bundle::getKeys() const {
    // Java: data.keys() -- an NPE when data is null.
    if (!root_) {
        throwJavaException("NullPointerException",
                            "Bundle::getKeys() on a null bundle");
    }
    return root_->keys();
}

// ---------------------------------------------------------------------------
// Scalar reads
// ---------------------------------------------------------------------------

bool Bundle::getBoolean(const char* key) const {
    json::Value* v = member(key);
    return v ? javaBoolValue(*v) : false;
}

int Bundle::getInt(const char* key) const {
    json::Value* v = member(key);
    if (!v) return 0;
    if (v->isNumber()) return numberToInt(*v);
    if (v->isString()) {
        int out = 0;
        if (parseJavaInt(v->asString(), &out)) return out;
    }
    return 0;
}

int64_t Bundle::getLong(const char* key) const {
    json::Value* v = member(key);
    if (!v) return 0;
    if (v->isNumber()) return numberToLong(*v);
    if (v->isString()) {
        int64_t out = 0;
        if (parseJavaLong(v->asString(), &out)) return out;
    }
    return 0;
}

float Bundle::getFloat(const char* key) const {
    // Java: (float) optDouble(key, 0.0) -- number, else parsed string.
    json::Value* v = member(key);
    if (!v) return 0.0f;
    if (v->isNumber()) return v->asFloat();
    if (v->isString()) {
        double out = 0.0;
        if (parseJavaDouble(v->asString(), &out)) return (float)out;
    }
    return 0.0f;
}

std::string Bundle::getString(const char* key) const {
    // Java: optString -- ANY value coerces via toString(); only absent/null
    // members give "".
    json::Value* v = member(key);
    if (!v) return std::string();
    switch (v->type()) {
        case json::Value::Type::STRING:
            return v->asString();
        case json::Value::Type::BOOL:
            return v->asBool() ? "true" : "false";
        case json::Value::Type::NUMBER: {
            if (v->isIntegral()) {
                char buf[24];
                std::snprintf(buf, sizeof(buf), "%lld", (long long)v->asLong());
                return std::string(buf);
            }
            return json::formatDouble(v->asDouble());
        }
        case json::Value::Type::OBJECT:
        case json::Value::Type::ARRAY:
            // org.json: a nested container coerces to its JSON text.
            return v->dump();
        case json::Value::Type::NUL:
            break;  // unreachable: member() never returns a JSON null
    }
    return std::string();
}

// ---------------------------------------------------------------------------
// Class / object reads
// ---------------------------------------------------------------------------

Class* Bundle::getClass(const char* key) const {
    std::string clName = getString(key);
    // Java: replace("class ", "") -- every occurrence, because Class.toString()
    // is "class fully.qualified.Name" and org.json quotes that verbatim.
    replaceAll(clName, "class ", "");
    if (clName.empty()) return nullptr;
    Class* cls = findClass(clName.c_str());
    if (!cls) {
        // Java: Reflection.forName reports and returns null; so do we, no
        // fatal (getClass is used for optional lookups).
        javaLog("Bundle::getClass(%s): unknown class '%s'", key, clName.c_str());
    }
    return cls;
}

Bundle Bundle::getBundle(const char* key) const {
    json::Value* v = member(key);
    if (!v || !v->isObject()) return Bundle(static_cast<json::Value*>(nullptr));
    // Java shares the JSONObject; our Bundle owns its tree, so this clones.
    return Bundle(cloneValue(*v));
}

Bundlable* Bundle::get(const char* key) const {
    Bundle sub = getBundle(key);
    return restoreBundlable(sub);
}

int Bundle::getEnum(const char* key, const char* const* names, int count) const {
    // Java: Enum.valueOf, falling back to constants[0] on anything that is
    // not an exact constant name (missing key, wrong type, no match).
    if (count > 0 && names != nullptr) {
        json::Value* v = member(key);
        if (v && v->isString()) {
            const std::string& s = v->asString();
            for (int i = 0; i < count; ++i) {
                if (names[i] != nullptr && s == names[i]) return i;
            }
        }
    }
    return 0;
}

// ---------------------------------------------------------------------------
// Array reads. A mismatch (missing key, not an array, one bad element) is
// Java's `return null` -- reported and an empty vector, never fatal. The one
// deliberate asymmetry with Java is documented in docs/SAVES.md: Java's outer
// catch abandons the elements parsed so far, we keep none either (we clear),
// so the observable result is the same "no data".
// ---------------------------------------------------------------------------

std::vector<int> Bundle::getIntArray(const char* key) const {
    std::vector<int> out;
    json::Value* v = member(key);
    if (!v || !v->isArray()) {
        javaLog("Bundle::getIntArray(%s): not an array", key);
        return out;
    }
    out.reserve(v->length());
    for (size_t i = 0; i < v->length(); ++i) {
        json::Value* e = v->at(i);
        if (e && e->isNumber()) { out.push_back(numberToInt(*e)); continue; }
        if (e && e->isString()) {
            int n = 0;
            if (parseJavaInt(e->asString(), &n)) { out.push_back(n); continue; }
        }
        javaLog("Bundle::getIntArray(%s): element %u is not a number", key,
                (unsigned)i);
        out.clear();
        return out;
    }
    return out;
}

std::vector<int64_t> Bundle::getLongArray(const char* key) const {
    std::vector<int64_t> out;
    json::Value* v = member(key);
    if (!v || !v->isArray()) {
        javaLog("Bundle::getLongArray(%s): not an array", key);
        return out;
    }
    out.reserve(v->length());
    for (size_t i = 0; i < v->length(); ++i) {
        json::Value* e = v->at(i);
        if (e && e->isNumber()) { out.push_back(numberToLong(*e)); continue; }
        if (e && e->isString()) {
            int64_t n = 0;
            if (parseJavaLong(e->asString(), &n)) { out.push_back(n); continue; }
        }
        javaLog("Bundle::getLongArray(%s): element %u is not a number", key,
                (unsigned)i);
        out.clear();
        return out;
    }
    return out;
}

std::vector<float> Bundle::getFloatArray(const char* key) const {
    std::vector<float> out;
    json::Value* v = member(key);
    if (!v || !v->isArray()) {
        javaLog("Bundle::getFloatArray(%s): not an array", key);
        return out;
    }
    // Java reads elements with optDouble(i, 0.0): a bad element is 0.0, the
    // array is NOT abandoned. Only the getJSONArray() above is strict.
    out.reserve(v->length());
    for (size_t i = 0; i < v->length(); ++i) {
        json::Value* e = v->at(i);
        if (!e) { out.push_back(0.0f); continue; }
        if (e->isNumber()) { out.push_back(e->asFloat()); continue; }
        if (e->isString()) {
            double d = 0.0;
            out.push_back(parseJavaDouble(e->asString(), &d) ? (float)d : 0.0f);
            continue;
        }
        out.push_back(0.0f);
    }
    return out;
}

std::vector<bool> Bundle::getBooleanArray(const char* key) const {
    std::vector<bool> out;
    json::Value* v = member(key);
    if (!v || !v->isArray()) {
        javaLog("Bundle::getBooleanArray(%s): not an array", key);
        return out;
    }
    out.reserve(v->length());
    for (size_t i = 0; i < v->length(); ++i) {
        json::Value* e = v->at(i);
        // getBoolean: bool, or "true"/"false" strings; anything else fails
        // the whole array in Java.
        if (e && (e->isBool() || e->isString())) {
            bool ok = true;
            bool value = false;
            if (e->isBool()) {
                value = e->asBool();
            } else if (equalsIgnoreCase(e->asString(), "true")) {
                value = true;
            } else if (equalsIgnoreCase(e->asString(), "false")) {
                value = false;
            } else {
                ok = false;
            }
            if (ok) { out.push_back(value); continue; }
        }
        javaLog("Bundle::getBooleanArray(%s): element %u is not a boolean",
                key, (unsigned)i);
        out.clear();
        return out;
    }
    return out;
}

std::vector<std::string> Bundle::getStringArray(const char* key) const {
    std::vector<std::string> out;
    json::Value* v = member(key);
    if (!v || !v->isArray()) {
        javaLog("Bundle::getStringArray(%s): not an array", key);
        return out;
    }
    out.reserve(v->length());
    for (size_t i = 0; i < v->length(); ++i) {
        json::Value* e = v->at(i);
        // org.json getString is strict: no toString coercion, a non-string
        // element makes the whole read fail.
        if (e && e->isString()) { out.push_back(e->asString()); continue; }
        javaLog("Bundle::getStringArray(%s): element %u is not a string", key,
                (unsigned)i);
        out.clear();
        return out;
    }
    return out;
}

std::vector<Class*> Bundle::getClassArray(const char* key) const {
    std::vector<Class*> out;
    json::Value* v = member(key);
    if (!v || !v->isArray()) {
        javaLog("Bundle::getClassArray(%s): not an array", key);
        return out;
    }
    out.reserve(v->length());
    for (size_t i = 0; i < v->length(); ++i) {
        json::Value* e = v->at(i);
        if (!e || !e->isString()) {
            javaLog("Bundle::getClassArray(%s): element %u is not a string",
                    key, (unsigned)i);
            out.clear();
            return out;
        }
        std::string clName = e->asString();
        replaceAll(clName, "class ", "");
        // Unknown names are null entries, not fatal: Java's forName reports
        // and returns null, and getClassArray stores it as-is.
        Class* cls = clName.empty() ? nullptr : findClass(clName.c_str());
        if (!cls && !clName.empty()) {
            javaLog("Bundle::getClassArray(%s): unknown class '%s'", key,
                    clName.c_str());
        }
        out.push_back(cls);
    }
    return out;
}

std::vector<Bundle> Bundle::getBundleArray(const char* key) const {
    std::vector<Bundle> out;
    json::Value* v = member(key);
    if (!v || !v->isArray()) {
        javaLog("Bundle::getBundleArray(%s): not an array", key);
        return out;
    }
    out.reserve(v->length());
    for (size_t i = 0; i < v->length(); ++i) {
        json::Value* e = v->at(i);
        if (!e || !e->isObject()) {
            javaLog("Bundle::getBundleArray(%s): element %u is not an object",
                    key, (unsigned)i);
            out.clear();
            return out;
        }
        out.push_back(Bundle(cloneValue(*e)));
    }
    return out;
}

std::vector<Bundle> Bundle::getBundleArray() const {
    return getBundleArray(DEFAULT_KEY);
}

std::vector<Bundlable*> Bundle::getCollection(const char* key) const {
    std::vector<Bundlable*> out;
    json::Value* v = member(key);
    if (!v || !v->isArray()) {
        javaLog("Bundle::getCollection(%s): not an array", key);
        return out;
    }
    for (size_t i = 0; i < v->length(); ++i) {
        json::Value* e = v->at(i);
        // JSON null: Java's getJSONObject(i) would throw and abandon the
        // REST of the collection; we skip it and keep going (documented
        // divergence -- the Java behaviour is plainly a bug, and putCollection
        // never writes nulls anyway).
        if (!e) {
            javaLog("Bundle::getCollection(%s): skipping null element %u", key,
                    (unsigned)i);
            continue;
        }
        if (!e->isObject()) {
            javaLog("Bundle::getCollection(%s): skipping non-object element %u",
                    key, (unsigned)i);
            continue;
        }
        Bundle sub(cloneValue(*e));
        // restoreBundlable is fatal on a missing/unknown __className (see
        // get()); a null return here means only "factory declined", and is
        // skipped exactly like Java's `if (O != null) list.add(O)`.
        Bundlable* object = restoreBundlable(sub);
        if (object) out.push_back(object);
    }
    return out;
}

// ---------------------------------------------------------------------------
// Writes. Java wraps every put in try/catch(JSONException); the only failure
// org.json can raise there is a non-finite number, which it refuses outright.
// So putFloat/putFloatArray check finiteness themselves, report, and leave
// the previous value in place. Everything else cannot fail.
// ---------------------------------------------------------------------------

void Bundle::putBool(const char* key, bool value) {
    mutableRoot()->putBool(key, value);
}

void Bundle::putInt(const char* key, int value) {
    mutableRoot()->putInt(key, value);
}

void Bundle::putLong(const char* key, int64_t value) {
    mutableRoot()->putInt(key, value);
}

void Bundle::putFloat(const char* key, float value) {
    // org.json: "JSON does not allow non-finite values." Java's catch then
    // keeps the old value; we skip the write entirely.
    if (!std::isfinite(value)) {
        javaLog("Bundle::putFloat(%s): non-finite value refused, key left "
                "unchanged", key);
        return;
    }
    mutableRoot()->putFloat(key, value);
}

void Bundle::putString(const char* key, const std::string& value) {
    mutableRoot()->putString(key, value);
}

void Bundle::putString(const char* key, const char* value) {
    // org.json put(key, (Object)null) REMOVES the key; that is the closest
    // thing to storing a null String, and game code can reach it.
    if (!value) {
        remove(key);
        return;
    }
    mutableRoot()->putString(key, value);
}

void Bundle::putClass(const char* key, const Class* value) {
    // Java: put(key, null Class) -> data.put(key, null) -> remove(key).
    if (!value) {
        remove(key);
        return;
    }
    // org.json stringifies an unknown object via toString(), and a Java Class
    // stringifies as "class fully.qualified.Name". getClass() strips the
    // prefix; this writes it.
    std::string spelled = "class ";
    spelled += value->name;
    mutableRoot()->putString(key, spelled);
}

void Bundle::putBundle(const char* key, const Bundle& bundle) {
    // Java: data.put(key, bundle.data) -- and when bundle.data is null that
    // is org.json's put(key, null), which removes the key.
    if (bundle.isNull()) {
        remove(key);
        return;
    }
    mutableRoot()->put(key, cloneValue(*bundle.root_));
}

void Bundle::putBundlable(const char* key, Bundlable* object) {
    // Java: `if (object != null)` -- a null writes nothing at all, not a null
    // member, not a removed key.
    if (!object) return;
    Bundle tmp;
    // __className FIRST. Java writes it before storeInBundle(); our
    // insertion-ordered DOM pins that position, which is what the save format
    // round-trip relies on (see docs/SAVES.md).
    tmp.putString(CLASS_NAME, object->javaClassName());
    object->storeInBundle(tmp);
    mutableRoot()->put(key, cloneValue(*tmp.root_));
}

void Bundle::putEnum(const char* key, const char* name) {
    // Java: `if (value != null)` -- a null enum writes nothing.
    if (!name) return;
    mutableRoot()->putString(key, name);
}

void Bundle::putEnum(const char* key, const char* const* names, int index) {
    // Index form of the overload above: `names` is null-terminated (same
    // contract as getEnum). An out-of-range index is a caller bug, reported
    // and ignored -- the Java idiom is `put(key, enumOrNull)`, which writes
    // nothing for null.
    if (index < 0 || names == nullptr) {
        javaLog("Bundle::putEnum(%s): index %d out of range", key, index);
        return;
    }
    // Walk from 0 and stop at the terminator: reading names[index] first would
    // be an out-of-bounds read whenever index is past the end of the list.
    for (int i = 0; i <= index; ++i) {
        if (names[i] == nullptr) {
            javaLog("Bundle::putEnum(%s): index %d past the end of the name "
                    "list", key, index);
            return;
        }
    }
    putEnum(key, names[index]);
}

void Bundle::putIntArray(const char* key, const int* values, size_t count) {
    SPD_ASSERT(values != nullptr || count == 0,
               "putIntArray: null values with a nonzero count");
    json::Value* arr = json::Value::makeArray();
    for (size_t i = 0; i < count; ++i) arr->pushInt(values[i]);
    mutableRoot()->put(key, arr);
}

void Bundle::putIntArray(const char* key, const std::vector<int>& values) {
    putIntArray(key, values.empty() ? nullptr : &values[0], values.size());
}

void Bundle::putLongArray(const char* key, const int64_t* values, size_t count) {
    SPD_ASSERT(values != nullptr || count == 0,
               "putLongArray: null values with a nonzero count");
    json::Value* arr = json::Value::makeArray();
    for (size_t i = 0; i < count; ++i) arr->pushInt(values[i]);
    mutableRoot()->put(key, arr);
}

void Bundle::putFloatArray(const char* key, const float* values, size_t count) {
    SPD_ASSERT(values != nullptr || count == 0,
               "putFloatArray: null values with a nonzero count");
    // One non-finite element aborts the whole put, like Java's catch around
    // the entire loop: the key keeps its previous value.
    for (size_t i = 0; i < count; ++i) {
        if (!std::isfinite(values[i])) {
            javaLog("Bundle::putFloatArray(%s): non-finite element at %u, key "
                    "left unchanged", key, (unsigned)i);
            return;
        }
    }
    json::Value* arr = json::Value::makeArray();
    for (size_t i = 0; i < count; ++i) arr->pushFloat(values[i]);
    mutableRoot()->put(key, arr);
}

void Bundle::putFloatArray(const char* key, const std::vector<float>& values) {
    putFloatArray(key, values.empty() ? nullptr : &values[0], values.size());
}

void Bundle::putBooleanArray(const char* key, const bool* values, size_t count) {
    SPD_ASSERT(values != nullptr || count == 0,
               "putBooleanArray: null values with a nonzero count");
    json::Value* arr = json::Value::makeArray();
    for (size_t i = 0; i < count; ++i) arr->push(json::Value::makeBool(values[i]));
    mutableRoot()->put(key, arr);
}

void Bundle::putStringArray(const char* key, const std::string* values, size_t count) {
    SPD_ASSERT(values != nullptr || count == 0,
               "putStringArray: null values with a nonzero count");
    json::Value* arr = json::Value::makeArray();
    for (size_t i = 0; i < count; ++i) arr->pushString(values[i]);
    mutableRoot()->put(key, arr);
}

void Bundle::putStringArray(const char* key, const std::vector<std::string>& values) {
    putStringArray(key, values.empty() ? nullptr : &values[0], values.size());
}

void Bundle::putClassArray(const char* key, const Class* const* values, size_t count) {
    SPD_ASSERT(values != nullptr || count == 0,
               "putClassArray: null values with a nonzero count");
    json::Value* arr = json::Value::makeArray();
    for (size_t i = 0; i < count; ++i) {
        // Java: array[i].getName() -- a null element is an NPE there.
        SPD_ASSERT(values[i] != nullptr,
                   "putClassArray: null Class element");
        // BARE name, no "class " prefix: the asymmetry with putClass is
        // Java's own, and getClassArray relies on it.
        arr->pushString(values[i]->name);
    }
    mutableRoot()->put(key, arr);
}

void Bundle::putCollection(const char* key, const std::vector<Bundlable*>& collection) {
    json::Value* arr = json::Value::makeArray();
    for (Bundlable* object : collection) {
        // Java skips nulls (and non-static member classes, which C++ has no
        // counterpart of).
        if (!object) continue;
        Bundle tmp;
        tmp.putString(CLASS_NAME, object->javaClassName());  // FIRST
        object->storeInBundle(tmp);
        arr->push(cloneValue(*tmp.root_));
    }
    mutableRoot()->put(key, arr);
}

// ---------------------------------------------------------------------------
// Aliases
// ---------------------------------------------------------------------------

void Bundle::addAlias(const char* javaName, const char* alias) {
    // Java: addAlias(cl, alias) -> aliases.put(alias, cl.getName()). The OLD
    // name (the alias) is the key; the live name is the value.
    aliasMap()[alias] = javaName;
}

void Bundle::clearAliasesForTest() { aliasMap().clear(); }

// ---------------------------------------------------------------------------
// Static serialisation
// ---------------------------------------------------------------------------

bool Bundle::read(const std::string& bytes, Bundle& out) {
    std::string text;
    // Sniffs the gzip magic exactly like Java's two-byte mark/reset.
    if (!gzip::decompressIfNeeded(bytes.data(), bytes.size(), text)) {
        javaLog("Bundle::read: gzip payload is corrupt");
        return false;
    }
    json::ParseError err;
    json::Value* parsed = json::parse(text, &err);
    if (!parsed) {
        javaLog("Bundle::read: malformed JSON at offset %u: %s",
                (unsigned)err.offset, err.message.c_str());
        return false;
    }
    if (parsed->isArray()) {
        // Java: a top-level array goes under DEFAULT_KEY in a fresh object.
        json::Value* wrap = json::Value::makeObject();
        wrap->put(DEFAULT_KEY, parsed);
        parsed = wrap;
    }
    if (!parsed->isObject()) {
        delete parsed;
        javaLog("Bundle::read: top-level JSON value is not an object");
        return false;
    }
    out.setJsonValue(parsed);  // takes ownership
    return true;
}

bool Bundle::write(std::string& out, bool compressed) const {
    // Java: bundle.data.toString() -- an NPE when data is null, and write()
    // does not catch NPE (only IOException), so the crash is honest parity.
    if (!root_) {
        throwJavaException("NullPointerException",
                            "Bundle::write() on a null bundle");
    }
    std::string text = root_->dump();
    if (!compressed) {
        out = text;
        return true;
    }
    if (!gzip::compress(text, out)) {
        javaLog("Bundle::write: gzip compression failed");
        return false;
    }
    return true;
}

}  // namespace spd
