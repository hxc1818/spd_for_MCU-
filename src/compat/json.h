// SPD-MCU -- minimal JSON DOM, shaped to match org.json as used by Bundle.java.
//
// Design notes (see docs/SAVES.md for the measurements this is based on):
//  * Objects PRESERVE INSERTION ORDER on write. (The Java game's pinned
//    org.json 20170516 actually emits java.util.HashMap order; we deliberately
//    do not emulate that -- see coordinator decision in board msg #8.)
//  * Numbers are kept as a raw lexeme plus a parsed double/int64/uint64, so that
//    reading "0.10000000149011612" is lossless and writing back our own value
//    uses the shortest round-trip form.
//  * No exceptions (built with -fno-exceptions): errors are reported via a
//    bool/`JsonError*` out-param that aborts loudly at the call site.
#ifndef SPD_COMPAT_JSON_H
#define SPD_COMPAT_JSON_H

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace spd {
namespace json {

enum class Type : uint8_t { Null, Bool, Int, Float, String, Array, Object };

class Value;

struct Member {
    std::string key;
    Value*      val;  // owned
};

// A JSON value. Kept as a POD-ish struct with a tag rather than a variant so it
// stays friendly to -fno-rtti / -fno-exceptions builds.
class Value {
public:
    Value();
    explicit Value(Type t);
    ~Value();
    Value(const Value&);
    Value& operator=(const Value&);

    Type type() const { return type_; }

    // -- accessors ---------------------------------------------------------
    bool        isNull() const { return type_ == Type::Null; }
    bool        isBool() const { return type_ == Type::Bool; }
    bool        isNumber() const { return type_ == Type::Int || type_ == Type::Float; }
    bool        isString() const { return type_ == Type::String; }
    bool        isArray() const { return type_ == Type::Array; }
    bool        isObject() const { return type_ == Type::Object; }

    bool        asBool() const { return b_; }
    // Java optInt/optLong semantics: truncation toward zero, 0 when unusable.
    int64_t     asLong() const;
    double      asDouble() const;
    float       asFloat() const { return (float)asDouble(); }
    const std::string& asString() const { return s_; }

    // -- object mutation ---------------------------------------------------
    // put() appends in call order, exactly like our contract requires.
    void put(const std::string& key, Value* v);
    void putBool(const std::string& key, bool v);
    void putInt(const std::string& key, int64_t v);
    void putFloat(const std::string& key, float v);
    void putDouble(const std::string& key, double v);
    void putString(const std::string& key, const std::string& v);
    void putNull(const std::string& key);

    bool        has(const std::string& key) const;
    bool        isMemberNull(const std::string& key) const;  // has() && isNull
    Value*      find(const std::string& key) const;          // nullptr if absent
    bool        remove(const std::string& key);
    size_t      size() const;
    // Ordered key list, matching iteration order used by the writer.
    std::vector<std::string> keys() const;

    // -- array mutation ----------------------------------------------------
    void   push(Value* v);
    void   pushInt(int64_t v);
    void   pushFloat(float v);
    void   pushString(const std::string& v);
    size_t length() const { return items_.size(); }
    Value* at(size_t i) const;

    // -- serialisation -----------------------------------------------------
    // Compact JSON, no whitespace -- identical in shape to org.json's toString().
    std::string dump() const;
    void dumpTo(std::string& out) const;

private:
    Type        type_;
    bool        b_ = false;
    int64_t     i_ = 0;      // Type::Int
    double      d_ = 0.0;    // Type::Float
    std::string s_;          // Type::String, or the raw number lexeme on read
    std::vector<Value*>     items_;    // Type::Array
    std::vector<Member>     members_;  // Type::Object
    int   objIndex(const std::string& key) const;  // -1 if absent
    void  freeContents();
};

// ---------------------------------------------------------------------------
// Parser. Liberal by design (see SAVES.md "incoming data"): accepts single
// quotes, unquoted keys, trailing commas, // and /* */ comments, any number
// spelling, and duplicate keys (last wins, first position kept).
// ---------------------------------------------------------------------------
struct ParseError {
    size_t      offset = 0;
    std::string message;
};

// Returns nullptr on failure and fills err. Caller owns the result.
Value* parse(const char* text, size_t len, ParseError* err);
Value* parse(const std::string& text, ParseError* err);

// ---------------------------------------------------------------------------
// Number formatting helpers, exposed for direct testing.
// ---------------------------------------------------------------------------

// Shortest decimal that round-trips through double (like Double.toString but
// without Java's forced ".0"/"E7" house style). e.g. 0.1 -> "0.1",
// 100 -> "100", 1e21 -> "1e+21".
std::string formatDouble(double v);
// Shortest decimal that round-trips through float. e.g. 0.1f -> "0.1".
std::string formatFloat(float v);

}  // namespace json
}  // namespace spd

#endif  // SPD_COMPAT_JSON_H
