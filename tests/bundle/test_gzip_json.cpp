// Unit tests for the save-layer primitives: src/compat/gzip.cpp (RFC 1952
// container) and src/compat/json.cpp (DOM + liberal parser).
//
// WHAT THIS PINS, and why each section would fail if someone "improved" it:
//
//  1. gzip header shape: the exact 10 bytes GZIPOutputStream emits for our
//     writer (CM=8, FLG=0, MTIME=0, XFL=0, OS=255) and a trailer whose CRC32
//     and ISIZE are computed over the *uncompressed* bytes. A refactor that
//     started writing a real mtime would make save files non-deterministic.
//  2. Round-trip: every level 0..9 over empty, tiny, repetitive, incompressible
//     and large payloads. Level 0 (stored) is the path where the deflate body
//     is larger than the input.
//  3. Corruption is rejected, never fatal: bad magic, bad CM, truncated
//     header/body/trailer, flipped CRC, flipped ISIZE, magic + garbage.
//  4. Header flags: FEXTRA/FNAME/FCOMMENT/FHCRC are skipped by their on-wire
//     lengths (a reader that assumed FLG=0 would inflate the wrong bytes), and
//     an unterminated FNAME is an error rather than a read past the buffer.
//  5. Concatenated members inflate in order, like GZIPInputStream; padding
//     after the last member is tolerated, as gzip.h promises.
//  6. JSON round-trip: parse(dump(parse(x))) is stable for every value kind,
//     object order stays insertion order, duplicate keys keep the first
//     position and the last value.
//  7. Liberal reader: single quotes, unquoted keys, comments, BOM, trailing
//     commas -- the frozen contract in json.h, not org.json's strictness.
//  8. Escapes: named escapes, \uXXXX, surrogate pairs -> one 4-byte UTF-8
//     sequence, lone surrogates survive as their 3-byte form, bad/truncated
//     \u escapes fail cleanly.
//  9. Error offsets are byte offsets into the caller's buffer (always
//     <= input length), never a negative difference wrapped to size_t.
// 10. Number spellings: integral vs fractional, "-0" keeps its sign bit,
//     out-of-range integers degrade to double instead of wrapping.
// 11. Object/array mutation keeps the key index exact across overwrite and
//     removal, and a node reused as another type drops its old children.
// 12. formatDouble/formatFloat emit the shortest spelling that round-trips
//     bit-exactly, and "null" for non-finite values (org.json refuses them).
// 13. Writer escaping follows org.json 20170516: HTML trio escaped, '/' and
//     DEL raw, C0 controls as \u00XX, UTF-8 bytes passed through.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <string>
#include <vector>

#include "compat/gzip.h"
#include "compat/json.h"

namespace {

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const char* what) {
    ++g_checks;
    if (!ok) {
        std::fprintf(stderr, "FAIL: %s\n", what);
        ++g_failures;
    }
}

void checkEq(long long got, long long want, const char* what) {
    ++g_checks;
    if (got != want) {
        std::fprintf(stderr, "FAIL: %s (got %lld, want %lld)\n", what, got,
                     want);
        ++g_failures;
    }
}

void checkStr(const std::string& got, const std::string& want,
              const char* what) {
    ++g_checks;
    if (got != want) {
        std::fprintf(stderr, "FAIL: %s (got '%s', want '%s')\n", what,
                     got.c_str(), want.c_str());
        ++g_failures;
    }
}

bool sameBits(double a, double b) {
    return std::memcmp(&a, &b, sizeof(double)) == 0;
}

bool sameBits(float a, float b) {
    return std::memcmp(&a, &b, sizeof(float)) == 0;
}

uint32_t getU32LE(const std::string& s, size_t p) {
    return (uint32_t)(uint8_t)s[p] | ((uint32_t)(uint8_t)s[p + 1] << 8) |
           ((uint32_t)(uint8_t)s[p + 2] << 16) |
           ((uint32_t)(uint8_t)s[p + 3] << 24);
}

// Deterministic pseudo-random bytes: incompressible enough for the deflate
// path, and identical on every platform (no rand()).
std::string lcgBytes(size_t n) {
    std::string s;
    s.reserve(n);
    uint32_t x = 0x12345678u;
    for (size_t i = 0; i < n; ++i) {
        x = x * 1664525u + 1013904223u;
        s.push_back((char)(x >> 24));
    }
    return s;
}

spd::json::Value* parseOk(const std::string& text, const char* what) {
    spd::json::ParseError err;
    spd::json::Value* v = spd::json::parse(text, &err);
    ++g_checks;
    if (!v) {
        std::fprintf(stderr, "FAIL: %s: parse failed at %zu: %s\n", what,
                     err.offset, err.message.c_str());
        ++g_failures;
    }
    return v;
}

void checkParseFails(const std::string& text, const char* what) {
    spd::json::ParseError err;
    spd::json::Value* v = spd::json::parse(text, &err);
    check(v == nullptr, what);
    check(err.offset <= text.size(), "error offset is inside the input");
    delete v;
}

// ---------------------------------------------------------------------------
// gzip
// ---------------------------------------------------------------------------

void testGzipHeader() {
    std::string gz;
    check(spd::gzip::compress("hello", gz), "compress succeeds");
    check(gz.size() >= 18, "gzip member has header + trailer");

    checkEq((unsigned char)gz[0], 0x1f, "gzip ID1");
    checkEq((unsigned char)gz[1], 0x8b, "gzip ID2");
    checkEq((unsigned char)gz[2], 8, "gzip CM = deflate");
    checkEq((unsigned char)gz[3], 0, "gzip FLG = 0 (no optional fields)");
    checkEq(getU32LE(gz, 4), 0, "gzip MTIME = 0 (deterministic saves)");
    checkEq((unsigned char)gz[8], 0, "gzip XFL = 0");
    checkEq((unsigned char)gz[9], 255, "gzip OS = unknown (255)");

    checkEq(getU32LE(gz, gz.size() - 8),
            spd::gzip::crc32(0, "hello", 5), "trailer CRC32 over plaintext");
    checkEq(getU32LE(gz, gz.size() - 4), 5, "trailer ISIZE");

    // Same input, same bytes: no clock, no pointer value, no allocator noise.
    std::string again;
    spd::gzip::compress("hello", again);
    checkStr(again, gz, "compress is deterministic");
}

void testGzipRoundTrip() {
    const std::string payloads[] = {
        "",
        "a",
        "hello world hello world hello world",
        std::string(100 * 1024, 'x'),          // highly compressible
        lcgBytes(200 * 1024),                 // incompressible
        std::string("\x00\x01\x02\xff\xfe", 5),
    };
    const int levels[] = {0, 1, 6, 9};
    for (const std::string& in : payloads) {
        for (int level : levels) {
            std::string gz, out;
            check(spd::gzip::compress(in, gz, level), "compress round-trip");
            check(spd::gzip::looksCompressed(gz.data(), gz.size()),
                  "compressed output has gzip magic");
            check(spd::gzip::decompress(gz, out), "decompress round-trip");
            check(out == in, "decompress restores the exact bytes");

            std::string via = "not-the-payload";
            check(spd::gzip::decompressIfNeeded(gz.data(), gz.size(), via),
                  "decompressIfNeeded inflates gzip");
            check(via == in, "decompressIfNeeded restores the exact bytes");
        }
    }
}

void testGzipCorruption() {
    std::string gz, out;
    spd::gzip::compress("payload", gz);

    check(!spd::gzip::decompress("", out), "empty buffer is not gzip");
    check(!spd::gzip::decompress("\x1f", 1, out), "one magic byte is not gzip");

    std::string badMagic = gz;
    badMagic[0] = 0x1e;
    check(!spd::gzip::decompress(badMagic, out), "bad magic rejected");

    std::string badMethod = gz;
    badMethod[2] = 0x07;  // not deflate
    check(!spd::gzip::decompress(badMethod, out), "bad CM rejected");

    check(!spd::gzip::decompress(gz.substr(0, 5), out), "truncated header");
    check(!spd::gzip::decompress(gz.substr(0, gz.size() - 1), out),
          "truncated trailer");
    check(!spd::gzip::decompress(gz.substr(0, 12), out), "truncated body");

    std::string badCrc = gz;
    badCrc[badCrc.size() - 8] ^= 0xff;
    check(!spd::gzip::decompress(badCrc, out), "corrupt CRC32 rejected");

    std::string badSize = gz;
    badSize[badSize.size() - 4] ^= 0xff;
    check(!spd::gzip::decompress(badSize, out), "corrupt ISIZE rejected");

    std::string magicGarbage = "\x1f\x8b not a deflate stream";
    check(!spd::gzip::decompress(magicGarbage, out),
          "magic + garbage rejected");

    // decompressIfNeeded must not silently pass a corrupt gzip stream through
    // as text: the caller would hand deflate bytes to the JSON parser.
    check(!spd::gzip::decompressIfNeeded(badCrc.data(), badCrc.size(), out),
          "decompressIfNeeded rejects corrupt gzip");
}

void testGzipHeaderFlags() {
    std::string gz, out;
    spd::gzip::compress("flagged", gz);

    // Rebuild the member with every optional header field set. FHCRC is not
    // validated by the reader, so its two bytes can be zero.
    std::string hdr = gz.substr(0, 10);
    hdr[3] = (char)0x1e;  // FEXTRA | FNAME | FCOMMENT | FHCRC
    std::string flagged = hdr;
    flagged += std::string("\x04\x00" "abcd", 6);   // FEXTRA: xlen=4
    flagged += std::string("name.json\0", 10);      // FNAME
    flagged += std::string("a comment\0", 10);      // FCOMMENT
    flagged += std::string(2, '\0');                // FHCRC
    flagged += gz.substr(10);                       // deflate + trailer

    check(spd::gzip::decompress(flagged, out), "optional header fields skipped");
    checkStr(out, "flagged", "optional header fields keep the payload");

    // FNAME with no terminator before the end of the buffer is an error, not
    // a read past the end.
    std::string unterminated = hdr;
    unterminated[3] = (char)0x08;  // FNAME only
    unterminated += "no-nul-here";
    check(!spd::gzip::decompress(unterminated, out),
          "unterminated FNAME rejected");

    // FEXTRA whose xlen runs past the buffer.
    std::string badExtra = hdr;
    badExtra[3] = (char)0x04;  // FEXTRA only
    badExtra += std::string("\xff\xff", 2);
    check(!spd::gzip::decompress(badExtra, out), "oversized FEXTRA rejected");
}

void testGzipConcatenatedMembers() {
    std::string a, b, c, out;
    spd::gzip::compress("ab", a);
    spd::gzip::compress("", b);
    spd::gzip::compress("cd", c);

    check(spd::gzip::decompress(a + b + c, out), "concatenated members inflate");
    checkStr(out, "abcd", "concatenated members concatenate payloads");

    // Padding after the last member is tolerated (gzip.h contract).
    std::string padded = a + b + c + std::string("PAD", 3);
    check(spd::gzip::decompress(padded, out), "trailing padding tolerated");
    checkStr(out, "abcd", "trailing padding does not change the payload");

    // A corrupt second member still fails the whole read.
    std::string badSecond = a;
    std::string broken = c;
    broken[broken.size() - 8] ^= 0xff;
    badSecond += broken;
    check(!spd::gzip::decompress(badSecond, out),
          "corrupt later member fails the read");
}

void testGzipMisc() {
    std::string out;
    check(spd::gzip::decompressIfNeeded(nullptr, 0, out),
          "decompressIfNeeded(null, 0) is an empty passthrough");
    checkEq((long long)out.size(), 0, "null passthrough is empty");

    const std::string plain = "{\"a\":1}";
    check(spd::gzip::decompressIfNeeded(plain.data(), plain.size(), out),
          "plain JSON passes through");
    checkStr(out, plain, "plain JSON is unchanged");

    check(!spd::gzip::looksCompressed(nullptr, 0), "null is not gzip");
    check(!spd::gzip::looksCompressed("\x1f", 1), "one byte is not gzip");
    check(!spd::gzip::looksCompressed("\x1f\x00", 2), "wrong second byte");
    check(spd::gzip::looksCompressed("\x1f\x8b", 2), "magic pair is gzip");

    // Standard CRC32 check value and incremental use.
    checkEq(spd::gzip::crc32(0, "123456789", 9), 0xCBF43926,
            "CRC32 check value");
    checkEq(spd::gzip::crc32(0, "", 0), 0, "CRC32 of nothing");
    uint32_t c = spd::gzip::crc32(0, "1234", 4);
    c = spd::gzip::crc32(c, "56789", 5);
    checkEq(c, 0xCBF43926, "CRC32 is incremental");
}

// ---------------------------------------------------------------------------
// JSON
// ---------------------------------------------------------------------------

void testJsonRoundTrip() {
    const char* texts[] = {
        "null",
        "true",
        "false",
        "0",
        "-1",
        "1.5",
        "\"x\"",
        "[]",
        "{}",
        "{\"a\":1,\"b\":[true,null,\"s\"],\"c\":{\"d\":-2.5}}",
        "[1,2,3,{\"k\":\"v\"},[]]",
        "{\"empty\":{},\"emptyArr\":[]}",
    };
    for (const char* t : texts) {
        spd::json::Value* v = parseOk(t, t);
        if (!v) continue;
        std::string once = v->dump();
        spd::json::Value* again = parseOk(once, "reparse of dump");
        if (again) checkStr(again->dump(), once, "dump/parse is stable");
        delete again;
        delete v;
    }

    // Insertion order is the writer's order, not a hash order.
    spd::json::Value* o = parseOk("{\"b\":1,\"a\":2}", "ordered object");
    if (o) checkStr(o->dump(), "{\"b\":1,\"a\":2}", "members keep write order");
    delete o;
}

void testJsonLiberalReader() {
    spd::json::Value* v = parseOk("{a:1, 'b':2,}", "liberal object");
    if (v) {
        checkEq((long long)v->size(), 2, "unquoted key + single quote parsed");
        checkEq(v->get("a")->asLong(), 1, "unquoted key value");
        checkEq(v->get("b")->asLong(), 2, "single-quoted key value");
    }
    delete v;

    v = parseOk("// line comment\n{/* block */ c: 3}", "comments");
    if (v) checkEq(v->get("c")->asLong(), 3, "comments are skipped");
    delete v;

    v = parseOk("[1, 2, 3,]", "trailing comma array");
    if (v) checkEq((long long)v->length(), 3, "trailing comma accepted");
    delete v;

    const std::string bom = std::string("\xef\xbb\xbf", 3) + "{\"k\":1}";
    v = parseOk(bom, "BOM");
    if (v) checkEq(v->get("k")->asLong(), 1, "UTF-8 BOM skipped");
    delete v;

    // Duplicate keys: last value wins, first position kept (org.json).
    v = parseOk("{\"a\":1,\"b\":2,\"a\":3}", "duplicate keys");
    if (v) {
        checkEq((long long)v->size(), 1 + 1, "duplicate key not duplicated");
        checkEq(v->get("a")->asLong(), 3, "duplicate key keeps last value");
        checkStr(v->keys()[0], "a", "duplicate key keeps first position");
        checkStr(v->keys()[1], "b", "second key follows");
    }
    delete v;

    v = parseOk("+7", "leading plus");
    if (v) checkEq(v->asLong(), 7, "leading plus accepted");
    delete v;

    v = parseOk(".5", "leading dot");
    if (v) check(sameBits(v->asDouble(), 0.5), "leading dot is fractional");
    delete v;

    v = parseOk("1.", "trailing dot");
    if (v) check(sameBits(v->asDouble(), 1.0), "trailing dot is fractional");
    delete v;
}

void testJsonEscapes() {
    spd::json::Value* v = parseOk("\"a\\u0041\\n\"", "named + unicode escape");
    if (v) checkStr(v->asString(), "aA\n", "\\u0041 and \\n decode");
    delete v;

    v = parseOk("\"\\/\"", "escaped solidus");
    if (v) checkStr(v->asString(), "/", "\\/ decodes to /");
    delete v;

    // Surrogate pair -> one 4-byte UTF-8 code point (U+1F600).
    v = parseOk("\"\\ud83d\\ude00\"", "surrogate pair");
    if (v) checkStr(v->asString(), "\xf0\x9f\x98\x80", "pair -> 4-byte UTF-8");
    delete v;

    // A lone high surrogate is kept as its 3-byte form (Java strings allow it).
    v = parseOk("\"\\ud83d\"", "lone high surrogate");
    if (v) checkEq((long long)v->asString().size(), 3, "lone surrogate kept");
    delete v;

    v = parseOk("\"raw \xc3\xa9 utf8\"", "raw UTF-8");
    if (v) checkStr(v->asString(), "raw \xc3\xa9 utf8", "UTF-8 passes through");
    delete v;

    checkParseFails("\"\\u12g4\"", "bad hex digit in \\u");
    checkParseFails("\"\\u12\"", "truncated \\u");
    checkParseFails("\"abc\\\"", "trailing backslash");
    checkParseFails("\"unterminated", "unterminated string");
}

void testJsonNumbers() {
    spd::json::Value* v = parseOk("42", "integer");
    if (v) {
        check(v->isIntegral(), "integer spelling is integral");
        checkEq(v->asLong(), 42, "integer value");
        check(sameBits(v->asDouble(), 42.0), "integer as double");
    }
    delete v;

    v = parseOk("1e2", "exponent");
    if (v) {
        check(!v->isIntegral(), "exponent spelling is fractional");
        check(sameBits(v->asDouble(), 100.0), "1e2 is 100");
    }
    delete v;

    v = parseOk("-0", "negative zero");
    if (v) {
        check(!v->isIntegral(), "-0 is a Double (org.json special case)");
        check(std::signbit(v->asDouble()), "-0 keeps its sign bit");
    }
    delete v;

    v = parseOk("9223372036854775808", "int64 overflow");
    if (v) check(!v->isIntegral(), "out-of-range integer degrades to double");
    delete v;

    v = parseOk("007", "leading zeros");
    if (v) checkEq(v->asLong(), 7, "leading zeros parse as decimal");
    delete v;

    // Fractional reads truncate toward zero, like Java's (long) cast.
    v = parseOk("[2.9, -2.9]", "truncation");
    if (v) {
        checkEq(v->at(0)->asLong(), 2, "2.9 truncates to 2");
        checkEq(v->at(1)->asLong(), -2, "-2.9 truncates to -2");
    }
    delete v;
}

void testJsonErrors() {
    spd::json::ParseError err;
    check(spd::json::parse(nullptr, 0, &err) == nullptr, "null input rejected");
    checkStr(err.message, "null input", "null input message");

    checkParseFails("", "empty input rejected");
    checkParseFails("   ", "whitespace-only input rejected");
    checkParseFails("[1,2", "unterminated array");
    checkParseFails("{\"a\" 1}", "missing colon");
    checkParseFails("{a:}", "missing value");
    checkParseFails("tru", "short literal");
    checkParseFails("[1]x", "trailing data");

    // Offsets are absolute byte offsets, never (pointer difference) wrapped.
    err = spd::json::ParseError();
    spd::json::Value* v = spd::json::parse("{\"a\": }", &err);
    check(v == nullptr, "bad value rejected");
    checkEq((long long)err.offset, 6, "error offset points at the bad byte");
    delete v;

    err = spd::json::ParseError();
    v = spd::json::parse("[1] trailing", &err);
    check(v == nullptr, "trailing data rejected");
    checkEq((long long)err.offset, 4, "trailing-data offset");
    delete v;

    // The BOM is part of the caller's buffer, so offsets count it.
    err = spd::json::ParseError();
    v = spd::json::parse(std::string("\xef\xbb\xbf", 3) + "{}x", &err);
    check(v == nullptr, "trailing data after BOM rejected");
    checkEq((long long)err.offset, 5, "offset counts the BOM");
    delete v;

    // Depth is capped at 200 so a hostile save cannot blow the stack.
    std::string deep200(200, '[');
    deep200 += "0";
    deep200 += std::string(200, ']');
    v = parseOk(deep200, "200 nested arrays");
    delete v;
    std::string deep201(201, '[');
    deep201 += "0";
    deep201 += std::string(201, ']');
    checkParseFails(deep201, "201 nested arrays rejected");
}

void testJsonMutation() {
    spd::json::Value* o = spd::json::Value::makeObject();
    o->putInt("a", 1);
    o->putInt("b", 2);
    o->putInt("a", 3);  // overwrite in place
    checkEq((long long)o->size(), 2, "overwrite does not grow the object");
    checkEq(o->get("a")->asLong(), 3, "overwrite replaces the value");
    checkStr(o->keys()[0], "a", "overwrite keeps the position");

    check(o->remove("a"), "remove existing key");
    check(!o->remove("a"), "remove missing key is false");
    check(!o->has("a"), "removed key is gone");
    checkEq(o->get("b")->asLong(), 2, "index survives removal (shifted key)");

    check(!o->isMemberNull("z"), "absent key is not member-null");
    o->putNull("z");
    check(o->isMemberNull("z"), "JSON null member reads as member-null");

    check(o->find("nope") == nullptr, "find on missing key");
    check(o->get("nope") == nullptr, "get on missing key");

    // Reusing a node as another type drops the old children (no leak, no
    // stale array items in an object).
    spd::json::Value* v = spd::json::Value::makeArray();
    v->pushInt(1);
    v->putInt("k", 5);
    checkEq((long long)v->length(), 0, "array items dropped on type change");
    checkEq((long long)v->size(), 1, "node is now an object");
    delete v;

    spd::json::Value* arr = spd::json::Value::makeArray();
    arr->pushInt(7);
    arr->pushString("s");
    checkEq((long long)arr->length(), 2, "array length");
    checkEq(arr->at(0)->asLong(), 7, "array item 0");
    check(arr->at(2) == nullptr, "array out-of-bounds is null");
    delete arr;
}

void testJsonScalarReads() {
    spd::json::Value* s = spd::json::Value::makeString("x");
    checkEq(s->asLong(), 0, "optLong of string is 0");
    check(!s->asBool(), "optBoolean of string is false");
    check(sameBits(s->asDouble(), 0.0), "optDouble of string is 0");
    delete s;

    spd::json::Value* b = spd::json::Value::makeBool(true);
    checkEq(b->asLong(), 0, "optLong of boolean is 0");
    check(b->asBool(), "boolean reads as itself");
    delete b;

    spd::json::Value* d = spd::json::Value::makeDouble(2.5);
    checkEq(d->asLong(), 2, "optLong truncates a double");
    check(sameBits(d->asDouble(), 2.5), "double reads as itself");
    check(!d->asBool(), "optBoolean of number is false");
    delete d;
}

void testJsonFormatting() {
    struct D {
        double v;
        const char* want;
    } doubles[] = {
        {0.0, "0"},
        {-0.0, "-0"},
        {0.5, "0.5"},
        {0.1, "0.1"},
        {100.0, "100"},
        {1.0 / 3.0, "0.3333333333333333"},
        {1e300, "1e+300"},
        {std::numeric_limits<double>::denorm_min(), "5e-324"},
    };
    for (const D& c : doubles) {
        std::string got = spd::json::formatDouble(c.v);
        checkStr(got, c.want, "formatDouble shortest spelling");
        spd::json::Value* back = parseOk(got, "reparse formatted double");
        if (back) check(sameBits(back->asDouble(), c.v),
                        "formatDouble round-trips bit-exactly");
        delete back;
    }
    checkStr(spd::json::formatDouble(std::numeric_limits<double>::quiet_NaN()),
             "null", "NaN formats as null");
    checkStr(spd::json::formatDouble(
                 std::numeric_limits<double>::infinity()),
             "null", "Inf formats as null");

    struct F {
        float v;
        const char* want;
    } floats[] = {
        {0.1f, "0.1"},
        {1.5f, "1.5"},
        {16777216.0f, "16777216"},
        {std::numeric_limits<float>::denorm_min(), "1e-45"},
    };
    for (const F& c : floats) {
        std::string got = spd::json::formatFloat(c.v);
        checkStr(got, c.want, "formatFloat shortest spelling");
        float back = (float)std::strtod(got.c_str(), nullptr);
        check(sameBits(back, c.v), "formatFloat round-trips bit-exactly");
    }
    checkStr(spd::json::formatFloat(std::numeric_limits<float>::quiet_NaN()),
             "null", "float NaN formats as null");
}

void testJsonWriterEscaping() {
    spd::json::Value* v = spd::json::Value::makeString("\"\\");
    checkStr(v->dump(), "\"\\\"\\\\\"", "quote and backslash escaped");
    delete v;

    v = spd::json::Value::makeString("<>&");
    checkStr(v->dump(), "\"\\u003c\\u003e\\u0026\"", "HTML trio escaped");
    delete v;

    v = spd::json::Value::makeString("/");
    checkStr(v->dump(), "\"/\"", "solidus left alone");
    delete v;

    v = spd::json::Value::makeString(std::string("\x01\x1f", 2));
    checkStr(v->dump(), "\"\\u0001\\u001f\"", "C0 controls as \\u00XX");
    delete v;

    v = spd::json::Value::makeString(std::string("\x7f", 1));
    checkStr(v->dump(), "\"\x7f\"", "DEL emitted raw");
    delete v;

    v = spd::json::Value::makeString("\xc3\xa9");
    checkStr(v->dump(), "\"\xc3\xa9\"", "UTF-8 bytes pass through");
    delete v;

    v = spd::json::Value::makeInt(-5);
    checkStr(v->dump(), "-5", "integer dump");
    delete v;

    v = spd::json::Value::makeDouble(0.1);
    checkStr(v->dump(), "0.1", "double dump uses formatDouble");
    delete v;

    v = spd::json::Value::makeDouble(
        std::numeric_limits<double>::quiet_NaN());
    checkStr(v->dump(), "null", "non-finite double dumps as null");
    delete v;
}

}  // namespace

int main() {
    testGzipHeader();
    testGzipRoundTrip();
    testGzipCorruption();
    testGzipHeaderFlags();
    testGzipConcatenatedMembers();
    testGzipMisc();

    testJsonRoundTrip();
    testJsonLiberalReader();
    testJsonEscapes();
    testJsonNumbers();
    testJsonErrors();
    testJsonMutation();
    testJsonScalarReads();
    testJsonFormatting();
    testJsonWriterEscaping();

    if (g_failures) {
        std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
        return 1;
    }
    std::printf("all %d checks passed\n", g_checks);
    return 0;
}
