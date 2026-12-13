// Messages text layer tests.
//
// WHAT THIS PINS
//   1. The generated tables (messages_data.generated.cpp): every bundle is
//      sorted strictly by key bytes, entries are contiguous in the blob,
//      language 0 is English, unknown codes are reported as not baked.
//   2. The Java golden vector tests/messages/golden_messages.txt, produced by
//      the real Java behaviour (see tests/messages/java/README.md):
//        get / cget        bundle lookup, class keys, superclass fallback
//        getfmt / fmt      String.format placeholders
//        decfmt            java.text.DecimalFormat
//        tostr / tohex     Double/Float/Integer/Long.toString, toHexString
//        tcase/cap/upper/lower  Messages string utilities
//      langinfo lines are only scanned for the per-language decimal
//      separator; langmatch/langlocale need the Languages enum, which is not
//      part of this layer, so they are skipped (documented, not silently).
//   3. Hand-pinned port-only behaviour: %u/%i (C-isms Java rejects), the
//      non-baked-language fallback, key normalization and NO_TEXT_FOUND.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <string>
#include <utility>
#include <vector>

#include "compat/java_format.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace {

using spd::FormatArg;
using spd::String;
using spd::formatArgs;
using spd::javaDoubleToString;
using spd::javaFloatToString;
using spd::javaIntegerToHexString;
using namespace spd::game::com::shatteredpixel::shatteredpixeldungeon::messages;

int g_checks = 0;
int g_failures = 0;
int g_line = 0;
std::string g_context;

void check(bool ok, const char* what) {
    ++g_checks;
    if (!ok) {
        std::fprintf(stderr, "FAIL: %s [%s]\n", what, g_context.c_str());
        ++g_failures;
    }
}

void checkEq(const String& got, const String& want, const char* what) {
    ++g_checks;
    if (got != want) {
        std::fprintf(stderr, "FAIL: %s [%s] (got \"%s\", want \"%s\")\n", what,
                     g_context.c_str(), got.c_str(), want.c_str());
        ++g_failures;
    }
}

// --- golden-file field unescaping ------------------------------------------
// The generator escapes \\ \n \r \t and C0 controls as \uXXXX; everything
// else is raw UTF-8.
std::string unescape(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] != '\\' || i + 1 >= s.size()) {
            out += s[i];
            continue;
        }
        const char e = s[++i];
        switch (e) {
            case '\\': out += '\\'; break;
            case 'n': out += '\n'; break;
            case 'r': out += '\r'; break;
            case 't': out += '\t'; break;
            case 'u': {
                if (i + 4 >= s.size()) {
                    out += '?';
                    break;
                }
                unsigned v = 0;
                for (int k = 0; k < 4; ++k) {
                    const char h = s[++i];
                    v <<= 4;
                    if (h >= '0' && h <= '9') v |= static_cast<unsigned>(h - '0');
                    else if (h >= 'a' && h <= 'f') v |= static_cast<unsigned>(h - 'a' + 10);
                    else if (h >= 'A' && h <= 'F') v |= static_cast<unsigned>(h - 'A' + 10);
                }
                spd::utf8Append(out, static_cast<spd::jchar>(v));
                break;
            }
            default: out += e; break;
        }
    }
    return out;
}

std::vector<std::string> splitTabs(const std::string& line) {
    std::vector<std::string> fields;
    size_t start = 0;
    while (true) {
        size_t hit = line.find('\t', start);
        if (hit == std::string::npos) {
            fields.push_back(line.substr(start));
            return fields;
        }
        fields.push_back(line.substr(start, hit - start));
        start = hit + 1;
    }
}

int parseInt(const std::string& s) {
    return static_cast<int>(std::strtol(s.c_str(), nullptr, 10));
}

long long parseLongLong(const std::string& s) {
    return std::strtoll(s.c_str(), nullptr, 10);
}

uint64_t parseHex64(const std::string& s) {
    return std::strtoull(s.c_str(), nullptr, 16);
}

// Arg descriptor -> FormatArg. Grammar in GenMessagesGolden.java.
FormatArg parseArg(const std::string& desc) {
    const char kind = desc.empty() ? '?' : desc[0];
    const std::string payload = desc.size() > 2 ? desc.substr(2) : std::string();
    switch (kind) {
        case 'i': return FormatArg(static_cast<int>(parseInt(payload)));
        case 'l': return FormatArg(parseLongLong(payload));
        case 'F': {
            const uint32_t bits = static_cast<uint32_t>(parseHex64(payload));
            float f;
            std::memcpy(&f, &bits, sizeof f);
            return FormatArg(f);
        }
        case 'D': {
            const uint64_t bits = parseHex64(payload);
            double d;
            std::memcpy(&d, &bits, sizeof d);
            return FormatArg(d);
        }
        case 's': return FormatArg(String(unescape(payload)));
        case 'c': return FormatArg(static_cast<spd::jchar>(parseInt(payload)));
        case 'b': return FormatArg(payload == "1");
        case 'n': return FormatArg(static_cast<const char*>(nullptr));
        default: std::fprintf(stderr, "bad arg descriptor %s\n", desc.c_str());
            std::exit(2);
    }
}

std::vector<FormatArg> parseArgs(const std::vector<std::string>& fields,
                                 size_t begin, size_t end) {
    std::vector<FormatArg> out;
    for (size_t i = begin; i < end; ++i) out.push_back(parseArg(fields[i]));
    return out;
}

String formatWith(const String& fmt, const std::vector<FormatArg>& args) {
    return formatArgs(fmt, args.data(), args.size());
}

// --- the language seam used by the golden replay ---------------------------
const char* g_language = "en";
const char* currentLanguage() { return g_language; }

// --- table invariants ------------------------------------------------------
void checkTables() {
    using namespace spd::game::com::shatteredpixel::shatteredpixeldungeon::messages;
    check(messagesdata::languageCount() >= 1, "at least one baked language");
    checkEq(String(messagesdata::languageCode(0)), String("en"),
            "English is baked first (fallback)");
    check(messagesdata::languageIndex("en") == 0, "languageIndex(en) == 0");
    check(messagesdata::languageIndex("zz") == -1, "unknown language is not baked");
    check(messagesdata::languageCode(messagesdata::languageCount()) == nullptr,
          "languageCode out of range is null");
    check(messagesdata::tableFor(0, messagesdata::BUNDLE_COUNT).entries == nullptr,
          "out-of-range bundle is an empty table");

    for (int lang = 0; lang < messagesdata::languageCount(); ++lang) {
        int prevEnd = -1;  // the blob is shared by all nine bundles
        for (int b = 0; b < messagesdata::BUNDLE_COUNT; ++b) {
            const messagesdata::Table t = messagesdata::tableFor(lang, b);
            check(t.count > 0, "every baked bundle has entries");
            for (int i = 0; i < t.count; ++i) {
                const messagesdata::Entry& e = t.entries[i];
                check(e.keyLength > 0, "key is non-empty");
                check(e.keyOffset == prevEnd || (prevEnd < 0 && e.keyOffset == 0),
                      "blob layout is contiguous (key after previous value)");
                check(e.valueOffset == e.keyOffset + e.keyLength,
                      "value follows its key in the blob");
                prevEnd = e.valueOffset + e.valueLength;
                if (i > 0) {
                    const messagesdata::Entry& p = t.entries[i - 1];
                    const int cmp = std::memcmp(t.blob + p.keyOffset,
                                                t.blob + e.keyOffset,
                                                static_cast<size_t>(
                                                    std::min(p.keyLength, e.keyLength)));
                    const bool sorted = cmp < 0 || (cmp == 0 && p.keyLength < e.keyLength);
                    check(sorted, "entries are strictly sorted by key bytes");
                }
            }
        }
    }
}

// --- one golden line ------------------------------------------------------
void replayLine(const std::vector<std::string>& f,
                const std::vector<std::string>& classNames,
                const std::vector<MessageClass>& classes,
                const std::vector<std::pair<std::string, char>>& separators) {
    const std::string& op = f[0];
    g_context = op + " " + (f.size() > 1 ? f[1] : std::string());
    if (op == "get") {
        checkEq(Messages::get(String(unescape(f[1]))), String(unescape(f[2])),
                "golden get");
    } else if (op == "cget") {
        // The chain is leaf-first; find the leaf by name. classes[] was built
        // in the same order, so index 0 is the leaf.
        (void)classNames;
        checkEq(Messages::get(&classes[0], String(unescape(f[2]))),
                String(unescape(f[3])), "golden cget");
    } else if (op == "getfmt") {
        String raw;
        const bool found = Messages::lookup(String(unescape(f[1])), &raw);
        check(found, "golden getfmt key exists");
        if (found) {
            const std::vector<FormatArg> args = parseArgs(f, 2, f.size() - 1);
            checkEq(formatWith(raw, args), String(unescape(f.back())),
                    "golden getfmt");
        }
    } else if (op == "fmt") {
        const std::vector<FormatArg> args = parseArgs(f, 2, f.size() - 1);
        checkEq(formatWith(String(unescape(f[1])), args),
                String(unescape(f.back())), "golden fmt");
    } else if (op == "decfmt") {
        const std::string& code = f[1];
        char sep = '.';
        for (const auto& entry : separators)
            if (entry.first == code) sep = entry.second;
        const uint64_t bits = parseHex64(f[3].substr(2));
        double v;
        std::memcpy(&v, &bits, sizeof v);
        checkEq(spd::decimalFormat(String(unescape(f[2])), v,
                                   static_cast<spd::jchar>(sep)),
                String(unescape(f[4])), "golden decfmt");
    } else if (op == "tostr") {
        const std::string& desc = f[1];
        String got;
        if (desc[0] == 'i') got = String(std::to_string(parseInt(desc.substr(2))));
        else if (desc[0] == 'l') got = String(std::to_string(parseLongLong(desc.substr(2))));
        else if (desc[0] == 'F') {
            const uint32_t bits = static_cast<uint32_t>(parseHex64(desc.substr(2)));
            float v;
            std::memcpy(&v, &bits, sizeof v);
            got = javaFloatToString(v);
        } else {
            const uint64_t bits = parseHex64(desc.substr(2));
            double v;
            std::memcpy(&v, &bits, sizeof v);
            got = javaDoubleToString(v);
        }
        checkEq(got, String(unescape(f[2])), "golden tostr");
    } else if (op == "tohex") {
        checkEq(javaIntegerToHexString(static_cast<int32_t>(parseInt(f[1].substr(2)))),
                String(unescape(f[2])), "golden tohex");
    } else if (op == "tcase" || op == "cap" || op == "upper" || op == "lower") {
        g_language = f[1].c_str();
        const String in(unescape(f[2]));
        String got;
        if (op == "tcase") got = Messages::titleCase(in);
        else if (op == "cap") got = Messages::capitalize(in);
        else if (op == "upper") got = Messages::upperCase(in);
        else got = Messages::lowerCase(in);
        checkEq(got, String(unescape(f[3])), "golden string utility");
        g_language = "en";
    } else if (op == "langinfo") {
        // Only the decimal separator is consumed (see file comment).
    } else if (op == "langmatch" || op == "langlocale") {
        // Languages enum not ported (out of scope for the text layer).
    } else {
        std::fprintf(stderr, "unknown golden op %s at line %d\n", op.c_str(),
                     g_line);
        ++g_failures;
    }
}

// --- hand-pinned port-only behaviour --------------------------------------
void checkPortSpecific() {
    g_context = "port-specific";
    g_language = "en";
    checkEq(Messages::get(String("no.such.key")), String(Messages::NO_TEXT_FOUND),
            "missing key is NO_TEXT_FOUND");
    checkEq(Messages::get(String("items.rings.ringofforce.name")),
            Messages::get(String("ITEMS.RINGS.RINGOFFORCE.NAME")),
            "keys are lower-cased (Locale.ENGLISH) before lookup");

    // %u and %i: C-isms kept for ported call sites; real Java rejects them,
    // so they are pinned here instead of in the golden file.
    checkEq(formatWith(String("%u"), {FormatArg(-1)}), String("4294967295"),
            "%u is the unsigned 32-bit reading of an int");
    checkEq(formatWith(String("%i"), {FormatArg(-7)}), String("-7"),
            "%i behaves as %d");
    checkEq(formatWith(String("%08x"), {FormatArg(-1)}), String("ffffffff"),
            "%x of a negative int is 32-bit two's complement");

    // Language seam: a language with no baked tables still reads English.
    const String englishName =
        Messages::get(String("items.rings.ringofforce.name"));
    g_language = "ru";
    checkEq(Messages::get(String("items.rings.ringofforce.name")), englishName,
            "unbaked language falls back to the English tables");
    checkEq(Messages::titleCase(String("hello world")), String("Hello world"),
            "non-English titleCase is sentence case");
    g_language = "en";
    checkEq(Messages::titleCase(String("the big x")), String("The Big x"),
            "English titleCase keeps the no-cap words");

    // The superclass chain ends at Object (whose superclass is null): a miss
    // on every link is NO_TEXT_FOUND, never an endless retry.
    static const MessageClass kObject{"java.lang.Object", nullptr};
    static const MessageClass kLeaf{
        "com.shatteredpixel.shatteredpixeldungeon.items.Leaf", &kObject};
    checkEq(Messages::get(&kLeaf, String("no_such_key")),
            String(Messages::NO_TEXT_FOUND),
            "superclass chain ending at Object returns NO_TEXT_FOUND");
    // A real inherited key: RingOfForce -> Ring -> KindofMisc -> Item.
    static const MessageClass kItem{
        "com.shatteredpixel.shatteredpixeldungeon.items.Item", nullptr};
    static const MessageClass kMisc{
        "com.shatteredpixel.shatteredpixeldungeon.items.KindofMisc", &kItem};
    static const MessageClass kRing{
        "com.shatteredpixel.shatteredpixeldungeon.items.rings.Ring", &kMisc};
    static const MessageClass kRingOfForce{
        "com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfForce",
        &kRing};
    checkEq(Messages::get(&kRingOfForce, String("prompt")),
            Messages::get(String("items.item.prompt")),
            "a key inherited from a superclass is found");
}

}  // namespace

int main() {
    Messages::setLanguageFn(currentLanguage);

    checkTables();

    const std::string path =
        std::string(SPD_SOURCE_DIR) + "/tests/messages/golden_messages.txt";
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        std::fprintf(stderr, "FAIL: cannot open %s\n", path.c_str());
        return 1;
    }

    std::vector<std::string> lines;
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        lines.push_back(line);
    }

    // Decimal separators per language, from the langinfo lines (code -> sep).
    std::vector<std::pair<std::string, char>> separators;
    for (const std::string& l : lines) {
        const std::vector<std::string> f = splitTabs(l);
        if (f.size() >= 5 && f[0] == "langinfo") {
            separators.emplace_back(
                f[1], static_cast<char>(parseInt(f[4])));
        }
    }

    for (const std::string& l : lines) {
        ++g_line;
        if (l.empty() || l[0] == '#') continue;
        const std::vector<std::string> f = splitTabs(l);
        if (f.empty()) continue;

        std::vector<std::string> classNames;
        std::vector<MessageClass> classes;
        if (f[0] == "cget") {
            size_t start = 0;
            const std::string& chain = f[1];
            while (true) {
                const size_t hit = chain.find('|', start);
                classNames.push_back(chain.substr(start, hit == std::string::npos
                                                             ? std::string::npos
                                                             : hit - start));
                if (hit == std::string::npos) break;
                start = hit + 1;
            }
            classes.resize(classNames.size());
            for (size_t i = 0; i < classNames.size(); ++i) {
                classes[i].name = classNames[i].c_str();
                classes[i].superclass =
                    i + 1 < classes.size() ? &classes[i + 1] : nullptr;
            }
        }
        replayLine(f, classNames, classes, separators);
    }

    checkPortSpecific();

    if (g_failures) {
        std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
        return 1;
    }
    std::printf("messages: all %d checks passed (%d golden lines)\n", g_checks,
                g_line);
    return 0;
}
