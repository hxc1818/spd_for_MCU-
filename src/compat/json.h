// SPD-MCU -- minimal JSON DOM for the Bundle save layer.
//
// Shape follows the coordinator's design decision (board #31):
//   * object storage is std::vector<Member> (authoritative, insertion-ordered)
//     plus an unordered_map<string,size_t> index for O(1) lookup;
//   * every mutation goes through setMember() so the index cannot drift;
//   * Value owns its children, is non-copyable, deletes recursively.
//
// Why not byte-exact with Java (board #8): the game's pinned org.json
// 20170516 emits java.util.HashMap order and uses Double.toString, which
// differs between desktop JDK, Android ART and RoboVM. The original saves are
// therefore not byte-stable across the game's own platforms, so our contract is
// SEMANTIC equivalence: insertion order on write, shortest round-trip floats,
// and a liberal reader. See docs/SAVES.md.
#ifndef SPD_COMPAT_JSON_H
#define SPD_COMPAT_JSON_H

#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace spd {
namespace json {

class Value;

struct Member {
    std::string key;
    Value*      val = nullptr;  // owned, never null for a live member
};

class Value {
public:
    enum class Type { NUL, BOOL, NUMBER, STRING, ARRAY, OBJECT };

    Value();
    explicit Value(Type t);
    ~Value();

    // No copying: children are owned raw pointers and there is no GC.
    Value(const Value&) = delete;
    Value& operator=(const Value&) = delete;

    // -- factories (caller owns the returned pointer) ----------------------
    static Value* makeNull();
    static Value* makeBool(bool v);
    static Value* makeInt(int64_t v);
    static Value* makeDouble(double v);
    static Value* makeString(const std::string& s);
    static Value* makeArray();
    static Value* makeObject();

    Type type() const { return type_; }

    bool isNull() const { return type_ == Type::NUL; }
    bool isBool() const { return type_ == Type::BOOL; }
    bool isNumber() const { return type_ == Type::NUMBER; }
    bool isString() const { return type_ == Type::STRING; }
    bool isArray() const { return type_ == Type::ARRAY; }
    bool isObject() const { return type_ == Type::OBJECT; }

    // -- scalar reads. Java opt* semantics: unusable type => 0 / false / "" --
    bool    asBool() const;
    int64_t asLong() const;    // truncates toward zero, like optLong
    double  asDouble() const;  // like optDouble
    float   asFloat() const { return (float)asDouble(); }
    const std::string& asString() const { return s_; }

    // True when the number was spelled without '.'/'e' on read, or was put as
    // an integer. Lets Bundle choose int vs float on the way out.
    bool isIntegral() const { return type_ == Type::NUMBER && integral_; }

    // -- object mutation ---------------------------------------------------
    // put() appends in call order; a repeated key replaces in place, keeping
    // its original position (org.json behaves the same way for an overwrite).
    void put(const std::string& key, Value* v);
    void putBool(const std::string& key, bool v);
    void putInt(const std::string& key, int64_t v);
    void putDouble(const std::string& key, double v);
    void putFloat(const std::string& key, float v) { putDouble(key, (double)v); }
    void putString(const std::string& key, const std::string& v);
    void putNull(const std::string& key);

    bool      has(const std::string& key) const;
    bool      isMemberNull(const std::string& key) const;  // Bundle.contains()
    Member*   find(const std::string& key);                // nullptr if absent
    const Member* find(const std::string& key) const;
    Value*    get(const std::string& key) const;           // nullptr if absent
    bool      remove(const std::string& key);
    size_t    size() const;
    const std::vector<Member>& members() const { return members_; }  // write order
    std::vector<std::string> keys() const;

    // -- array mutation ----------------------------------------------------
    void    push(Value* v);
    void    pushInt(int64_t v);
    void    pushDouble(double v);
    void    pushFloat(float v) { pushDouble((double)v); }
    void    pushString(const std::string& v);
    size_t  length() const { return items_.size(); }
    Value*  at(size_t i) const;
    const std::vector<Value*>& items() const { return items_; }

    // -- serialisation -----------------------------------------------------
    std::string dump() const;  // compact, org.json-shaped escaping
    void        dumpTo(std::string& out) const;

private:
    Type        type_ = Type::NUL;
    bool        b_ = false;
    bool        integral_ = false;
    int64_t     i_ = 0;
    double      d_ = 0.0;
    std::string s_;

    std::vector<Value*>            items_;    // Type::ARRAY
    std::vector<Member>            members_;  // Type::OBJECT, authoritative order
    std::unordered_map<std::string, size_t> index_;  // key -> members_ index

    void setMember(const std::string& key, Value* v);
    void clearContents();
};

// ---------------------------------------------------------------------------
// Parser. Liberal by design: single quotes, unquoted keys, trailing commas,
// // and /* */ comments, any number spelling, duplicate keys (last wins, first
// position kept), and surrounding whitespace. A leading UTF-8 BOM is skipped.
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
// Shortest decimal that round-trips: 0.1f -> "0.1", 100.0 -> "100".
// Non-finite values (which org.json refuses to write at all) emit "null".
// ---------------------------------------------------------------------------
std::string formatDouble(double v);
std::string formatFloat(float v);

}  // namespace json
}  // namespace spd

#endif  // SPD_COMPAT_JSON_H
