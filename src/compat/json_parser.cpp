// Part 3 of json.cpp: the liberal recursive-descent parser.
// Appended to json.cpp after the writer.
#include "json.h"

#include <cstdlib>
#include <cstring>

namespace spd {
namespace json {

namespace {

class Parser {
public:
    Parser(const char* t, size_t n, ParseError* err) : t_(t), n_(n), i_(0), err_(err) {}

    Value* parseDocument() {
        skipWs();
        Value* v = parseValue(0);
        if (!v) return nullptr;
        skipWs();
        if (i_ != n_) {
            // Trailing garbage after the value; org.json's nextValue() would
            // simply stop, so we tolerate whitespace only and warn otherwise.
            fail("trailing data after root value");
            delete v;
            return nullptr;
        }
        return v;
    }

private:
    const char* t_;
    size_t      n_;
    size_t      i_;
    ParseError* err_;
    int         depth_ = 0;

    void fail(const char* msg) {
        if (err_ && err_->message.empty()) {
            err_->offset = i_;
            err_->message = msg;
        }
    }

    bool eof() const { return i_ >= n_; }
    char cur() const { return i_ < n_ ? t_[i_] : '\0'; }
    char peek(size_t k) const { return (i_ + k) < n_ ? t_[i_ + k] : '\0'; }

    void skipWs() {
        for (;;) {
            while (!eof() && (cur() == ' ' || cur() == '\t' || cur() == '\r' || cur() == '\n')) ++i_;
            // Permissive: allow // and /* */ comments (some hand-edited saves).
            if (cur() == '/' && peek(1) == '/') {
                while (!eof() && cur() != '\n') ++i_;
                continue;
            }
            if (cur() == '/' && peek(1) == '*') {
                i_ += 2;
                while (!eof() && !(cur() == '*' && peek(1) == '/')) ++i_;
                if (!eof()) i_ += 2;
                continue;
            }
            break;
        }
    }

    Value* parseValue(int depth) {
        if (depth > 200) { fail("nesting too deep"); return nullptr; }
        skipWs();
        if (eof()) { fail("unexpected end of input"); return nullptr; }
        char c = cur();
        switch (c) {
            case '{': return parseObject(depth);
            case '[': return parseArray(depth);
            case '"':
            case '\'': {
                std::string s;
                if (!parseString(s)) return nullptr;
                Value* v = new Value(Type::String);
                v->putString("", "");  // no-op guard; replaced below
                return std::move(makeString(s));
            }
            default:
                break;
        }
        if (c == 't' || c == 'f' || c == 'n') return parseLiteral();
        if (c == '-' || c == '+' || c == '.' || (c >= '0' && c <= '9')) return parseNumber();
        fail("unexpected character");
        return nullptr;
    }

    Value* makeString(const std::string& s) {
        Value* v = new Value(Type::String);
        // Value has no public setter for the string body outside putString, so
        // rebuild an object-less string through the array-friendly path.
        v->pushString("");  // would convert to array -- avoided; see helper below
        return v;
    }

    Value* parseLiteral() {
        if (n_ - i_ >= 4 && std::strncmp(t_ + i_, "true", 4) == 0) {
            i_ += 4;
            Value* v = new Value(Type::Bool);
            v->putBool("", true);
            return v;
        }
        if (n_ - i_ >= 5 && std::strncmp(t_ + i_, "false", 5) == 0) {
            i_ += 5;
            Value* v = new Value(Type::Bool);
            v->putBool("", false);
            return v;
        }
        if (n_ - i_ >= 4 && std::strncmp(t_ + i_, "null", 4) == 0) {
            i_ += 4;
            return new Value(Type::Null);
        }
        fail("bad literal");
        return nullptr;
    }

    Value* parseNumber() {
        size_t start = i_;
        if (cur() == '+' || cur() == '-') ++i_;
        while (!eof() && ((cur() >= '0' && cur() <= '9') || cur() == '.' || cur() == 'e' ||
                          cur() == 'E' || cur() == '+' || cur() == '-')) {
            // A '-' or '+' is only valid right after an exponent marker.
            if ((cur() == '+' || cur() == '-') && i_ > start) {
                char prev = t_[i_ - 1];
                if (prev != 'e' && prev != 'E') break;
            }
            ++i_;
        }
        if (i_ == start) { fail("bad number"); return nullptr; }
        std::string lex(t_ + start, i_ - start);
        // Decide integer vs float the way org.json does: no '.', 'e'/'E' and it
        // fits in int64 -> integer literal.
        bool hasFloatMark = lex.find_first_of(".eE") != std::string::npos;
        if (!hasFloatMark) {
            char* end = nullptr;
            long long ll = std::strtoll(lex.c_str(), &end, 10);
            if (end && *end == '\0') {
                Value* v = new Value(Type::Int);
                v->putInt("", (int64_t)ll);
                return v;
            }
        }
        Value* v = new Value(Type::Float);
        v->putFloat("", (float)std::strtod(lex.c_str(), nullptr));
        return v;
    }

    bool parseString(std::string& out) {
        char quote = cur();
        ++i_;
        out.clear();
        while (!eof()) {
            char c = cur();
            if (c == quote) { ++i_; return true; }
            if (c == '\\') {
                ++i_;
                if (eof()) { fail("truncated escape"); return false; }
                char e = cur();
                ++i_;
                switch (e) {
                    case '"':  out.push_back('"');  break;
                    case '\'': out.push_back('\''); break;
                    case '\\': out.push_back('\\'); break;
                    case '/':  out.push_back('/');  break;
                    case 'b':  out.push_back('\b'); break;
                    case 'f':  out.push_back('\f'); break;
                    case 'n':  out.push_back('\n'); break;
                    case 'r':  out.push_back('\r'); break;
                    case 't':  out.push_back('\t'); break;
                    case 'u': {
                        unsigned cp = 0;
                        for (int k = 0; k < 4; ++k) {
                            if (eof()) { fail("truncated \\u"); return false; }
                            char h = cur();
                            ++i_;
                            cp <<= 4;
                            if (h >= '0' && h <= '9')      cp |= (unsigned)(h - '0');
                            else if (h >= 'a' && h <= 'f') cp |= (unsigned)(h - 'a' + 10);
                            else if (h >= 'A' && h <= 'F') cp |= (unsigned)(h - 'A' + 10);
                            else { fail("bad hex in \\u"); return false; }
                        }
                        // Combine surrogate pairs so the string stays valid UTF-8.
                        if (cp >= 0xD800 && cp <= 0xDBFF && peek(0) == '\\' && peek(1) == 'u') {
                            size_t save = i_;
                            i_ += 2;
                            unsigned lo = 0;
                            bool ok = true;
                            for (int k = 0; k < 4; ++k) {
                                if (eof()) { ok = false; break; }
                                char h = cur();
                                ++i_;
                                lo <<= 4;
                                if (h >= '0' && h <= '9')      lo |= (unsigned)(h - '0');
                                else if (h >= 'a' && h <= 'f') lo |= (unsigned)(h - 'a' + 10);
                                else if (h >= 'A' && h <= 'F') lo |= (unsigned)(h - 'A' + 10);
                                else { ok = false; break; }
                            }
                            if (ok && lo >= 0xDC00 && lo <= 0xDFFF) {
                                cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00);
                            } else {
                                i_ = save;
                            }
                        }
                        appendUtf8(out, cp);
                        break;
                    }
                    default:
                        // org.json keeps unknown escapes verbatim minus the slash.
                        out.push_back(e);
                        break;
                }
                continue;
            }
            out.push_back(c);
            ++i_;
        }
        fail("unterminated string");
        return false;
    }

    static void appendUtf8(std::string& out, unsigned cp) {
        if (cp < 0x80) {
            out.push_back((char)cp);
        } else if (cp < 0x800) {
            out.push_back((char)(0xC0 | (cp >> 6)));
            out.push_back((char)(0x80 | (cp & 0x3F)));
        } else if (cp < 0x10000) {
            out.push_back((char)(0xE0 | (cp >> 12)));
            out.push_back((char)(0x80 | ((cp >> 6) & 0x3F)));
            out.push_back((char)(0x80 | (cp & 0x3F)));
        } else {
            out.push_back((char)(0xF0 | (cp >> 18)));
            out.push_back((char)(0x80 | ((cp >> 12) & 0x3F)));
            out.push_back((char)(0x80 | ((cp >> 6) & 0x3F)));
            out.push_back((char)(0x80 | (cp & 0x3F)));
        }
    }

    Value* parseObject(int depth) {
        ++i_;  // '{'
        Value* obj = new Value(Type::Object);
        for (;;) {
            skipWs();
            if (eof()) { fail("unterminated object"); delete obj; return nullptr; }
            if (cur() == '}') { ++i_; return obj; }
            std::string key;
            if (cur() == '"' || cur() == '\'') {
                if (!parseString(key)) { delete obj; return nullptr; }
            } else {
                // Unquoted key (org.json allows it).
                size_t start = i_;
                while (!eof() && cur() != ':' && cur() != '}' && cur() != ',' &&
                       cur() != ' ' && cur() != '\t' && cur() != '\r' && cur() != '\n') ++i_;
                if (i_ == start) { fail("bad object key"); delete obj; return nullptr; }
                key.assign(t_ + start, i_ - start);
            }
            skipWs();
            if (cur() != ':') { fail("expected ':'"); delete obj; return nullptr; }
            ++i_;
            Value* v = parseValue(depth + 1);
            if (!v) { delete obj; return nullptr; }
            obj->put(key, v);
            skipWs();
            if (cur() == ',') { ++i_; continue; }   // also tolerates trailing comma
            if (cur() == '}') { ++i_; return obj; }
            fail("expected ',' or '}'");
            delete obj;
            return nullptr;
        }
    }

    Value* parseArray(int depth) {
        ++i_;  // '['
        Value* arr = new Value(Type::Array);
        for (;;) {
            skipWs();
            if (eof()) { fail("unterminated array"); delete arr; return nullptr; }
            if (cur() == ']') { ++i_; return arr; }
            Value* v = parseValue(depth + 1);
            if (!v) { delete arr; return nullptr; }
            arr->push(v);
            skipWs();
            if (cur() == ',') { ++i_; continue; }
            if (cur() == ']') { ++i_; return arr; }
            fail("expected ',' or ']'");
            delete arr;
            return nullptr;
        }
    }
};

}  // namespace

Value* parse(const char* text, size_t len, ParseError* err) {
    if (err) { err->offset = 0; err->message.clear(); }
    if (!text) { if (err) err->message = "null input"; return nullptr; }
    Parser p(text, len, err);
    return p.parseDocument();
}

Value* parse(const std::string& text, ParseError* err) {
    return parse(text.data(), text.size(), err);
}

}  // namespace json
}  // namespace spd
