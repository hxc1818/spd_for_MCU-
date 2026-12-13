// SPD-MCU -- minimal JSON DOM, shaped to match org.json as used by Bundle.java.
//
// Design notes (see docs/SAVES.md for the measurements behind this):
//  * Objects PRESERVE INSERTION ORDER on write. Our contract (board #8) is
//    semantic equivalence, not byte equality: the Java game's pinned org.json
//    20170516 actually emits java.util.HashMap order, and its Double.toString
//    differs between desktop JDK / ART / RoboVM, so the original saves are not
//    byte-stable across platforms either. We deliberately do not emulate that.
//  * Numbers keep a parsed double/int64 so that reading "0.10000000149011612"
//    (what Java writes for a float field) is lossless, while writing back uses
//    the shortest round-trip form ("0.1").
//  * No exceptions (built with -fno-exceptions): errors come back as a null
//    pointer plus a ParseError, and the caller aborts loudly.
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

// A JSON value. Tagged struct rather than a variant, so it stays friendly to
// -fno-rtti/-fno-exceptions builds.
class Value {
public:
    Value();
    explicit Value(Type t);
    ~Value();
    Value(const Value&);
    Value& operator=(const Value&);

    // -- factories (caller owns the returned pointer) ----------------------
    static Value* makeNull();
    static Value* makeBool(bool v);
    static Value* makeInt(int64_t v);
    static Value* makeFloat(float v);
    static Value* makeDouble(double v);
    static Value* makeString(const std::string& s);
    static Value* makeArray();
    static Value* makeObject();

    Type type() const { return type_; }

    // -- type tests --------------------------------------------------------
    bool isNull() const { return type_ == Type::Null; }
    bool isBool() const { return type_ == Type::Bool; }
    bool isNumber() const { return type_ == Type::Int || type_ == Type::Float; }
    bool isString() const { return type_ == Type::String; }
    bool isArray() const { return type_ == Type::Array; }
    bool isObject() const { return type_ == Type::Object; }

    // -- scalar reads. Java opt* semantics: unusable type yields 0/false/"" --
    bool    asBool() const;
    int64_t asLong() const;    // truncates toward zero, like optLong
    double  asDouble() const;  // like optDouble
    float   asFloat() const { return (float)asDouble(); }
    const std::string& asString() const { return s_; }

    // -- object mutation ---------------------------------------------------
    // put() appends in call order; a repeated key replaces in place (org.json
    // also keeps the original position for an overwritten key).
    void put(const std::string& key, Value* v);
    void putBool(const std::string& key, bool v);
    void putInt(const std::string& key, int64_t v);
    void putFloat(const std::string& key, float v);
    void putDouble(const std::string& key, double v);
    void putString(const std::string& key, const std::string& v);
    void putNull(const std::string& key);

    bool   has(const std::string& key) const;
    bool   hasNonNull(const std::string& key) const;  // Bundle.contains()
    Value* find(const std::string& key) const;        // nullptr if absent
    bool   remove(const std::string& key);
    size_t size() const;
    std::vector<std::string> keys() const;

    // -- array mutation ----------------------------------------------------
    void    push(Value* v);
    void    pushInt(int64_t v);
    void    pushFloat(float v);
    void    pushString(const std::string& v);
    size_t  length() const { return items_.size(); }
    Value*  at(size_t i) const;

    // -- serialisation -----------------------------------------------------
    std::string dump() const;            // compact, org.json-shaped
    void        dumpTo(std::string& out) const;

private:
    Type        type_;
    bool        b_ = false;
    int64_t     i_ = 0;
    double      d_ = 0.0;
    std::string s_;
    std::vector<Value*>   items_;    // Type::Array
    std::vector<Value*>   members_;  // Type::Object (paired with memberKeys_)
    std::vector<std::string> memberKeys_;

    int  objIndex(const std::string& key) const;  // -1 if absent
    void freeContents();
};

// ---------------------------------------------------------------------------
// Parser. Liberal by design: accepts single quotes, unquoted keys, trailing
// commas, // and /* */ comments, any number spelling, duplicate keys (last
// wins, first position kept), and surrounding whitespace.
// ---------------------------------------------------------------------------
struct ParseError {
    size_t      offset = 0;
    std::string message;
};

// Returns nullptr on failure and fills err. Caller owns the result.
Value* parse(const char* text, size_t len, ParseError* err);
Value* parse(const std::string& text, ParseError* err);

// ---------------------------------------------------------------------------
// Number formatting, exposed so tests can pin the exact spellings.
// Shortest decimal that round-trips (0.1f -> "0.1", 100.0 -> "100").
// Non-finite values (which org.json refuses to write at all) emit "null".
// ---------------------------------------------------------------------------
std::string formatDouble(double v);
std::string formatFloat(float v);

}  // namespace json
}  // namespace spd

#endif  // SPD_COMPAT_JSON_H
