// SPD C++17 port -- Messages.java implementation. See Messages.h for the
// contract, the language seam and the documented deviations.
//
// NOTE ON STRING HELPERS: this file does its small string work on std::string
// (ASCII case mapping, UTF-8 code-point scan). That is the same policy as
// java_string.h -- ASCII-only case mapping over UTF-8 -- and it keeps the
// text layer independent of java_string.cpp. Two Java operations are spelled
// out by hand here:
//   * titleCase's  str.split("(?<=\\p{Zs})")  -> splitAfterZs()
//   * titleCase's  replaceAll(":|[0-9]", "")   -> stripColonAndDigits()
// Both are exact for the data (see Messages.h); using the regex engine for
// two fixed patterns would add a dependency for no fidelity.
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

#include <algorithm>
#include <cstdint>
#include <cstring>

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace messages {

namespace {

Messages::LanguageFn g_languageFn = nullptr;

// The Java package prefix stripped from class names before building a key.
const char* const kClassPrefix = "com.shatteredpixel.shatteredpixeldungeon.";

// Index into the baked language list; unbaked codes fall back to English,
// which the bake tool always emits first (MessagesData.h).
int currentLanguage() {
	const char* code = g_languageFn ? g_languageFn() : nullptr;
	const int index = messagesdata::languageIndex(code);
	return index >= 0 ? index : 0;
}

// Compares an entry's key bytes with a key, in the tables' sort order
// (UTF-8 bytes; UTF-8 preserves code-point order, which is what the bake
// tool sorted by).
int compareEntryKey(const messagesdata::Table& t, const messagesdata::Entry& e,
                    const std::string& key) {
	const int n = std::min(e.keyLength, static_cast<int>(key.size()));
	const int c = std::memcmp(t.blob + e.keyOffset, key.data(),
	                          static_cast<size_t>(n));
	if (c != 0) return c;
	return e.keyLength - static_cast<int>(key.size());
}

const messagesdata::Entry* findEntry(const messagesdata::Table& t,
                                     const std::string& key) {
	int lo = 0;
	int hi = t.count - 1;
	while (lo <= hi) {
		const int mid = lo + (hi - lo) / 2;
		const int c = compareEntryKey(t, t.entries[mid], key);
		if (c < 0) lo = mid + 1;
		else if (c > 0) hi = mid - 1;
		else return &t.entries[mid];
	}
	return nullptr;
}

// Locale.ENGLISH lower/upper case for this data: ASCII only, exactly like
// String::toLowerCase/toUpperCase (java_string.h documents the deviation).
std::string asciiLower(std::string s) {
	for (char& c : s)
		if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
	return s;
}

std::string asciiUpper(std::string s) {
	for (char& c : s)
		if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
	return s;
}

// Byte length of the UTF-8 sequence at s[i] (1 if malformed), same rule as
// utf8SeqLen() in java_string.h.
int seqLen(const std::string& s, size_t i) {
	const unsigned char c = static_cast<unsigned char>(s[i]);
	const int need = c < 0x80 ? 1 : (c >> 5) == 0x6 ? 2 : (c >> 4) == 0xE ? 3
	                 : (c >> 3) == 0x1E ? 4 : 1;
	if (i + static_cast<size_t>(need) > s.size()) return 1;
	for (int k = 1; k < need; ++k)
		if ((static_cast<unsigned char>(s[i + k]) & 0xC0) != 0x80) return 1;
	return need;
}

// String::length() semantics: number of code points.
int codePointCount(const std::string& s) {
	int n = 0;
	size_t i = 0;
	while (i < s.size()) {
		i += static_cast<size_t>(seqLen(s, i));
		++n;
	}
	return n;
}

// Decodes the code point at s[i]; *len receives its byte length.
jchar decodeAt(const std::string& s, size_t i, int* len) {	const unsigned char c = static_cast<unsigned char>(s[i]);
	const int n = seqLen(s, i);
	*len = n;
	switch (n) {
		case 1: return c;
		case 2: return static_cast<jchar>(((c & 0x1F) << 6) |
		          (static_cast<unsigned char>(s[i + 1]) & 0x3F));
		case 3: return static_cast<jchar>(((c & 0x0F) << 12) |
		          ((static_cast<unsigned char>(s[i + 1]) & 0x3F) << 6) |
		          (static_cast<unsigned char>(s[i + 2]) & 0x3F));
		default: return static_cast<jchar>(((c & 0x07) << 18) |
		          ((static_cast<unsigned char>(s[i + 1]) & 0x3F) << 12) |
		          ((static_cast<unsigned char>(s[i + 2]) & 0x3F) << 6) |
		          (static_cast<unsigned char>(s[i + 3]) & 0x3F));
	}
}

void appendUtf8(std::string& out, jchar cp) {
	const uint32_t c = static_cast<uint32_t>(cp);
	if (c < 0x80) {
		out.push_back(static_cast<char>(c));
	} else if (c < 0x800) {
		out.push_back(static_cast<char>(0xC0 | (c >> 6)));
		out.push_back(static_cast<char>(0x80 | (c & 0x3F)));
	} else if (c < 0x10000) {
		out.push_back(static_cast<char>(0xE0 | (c >> 12)));
		out.push_back(static_cast<char>(0x80 | ((c >> 6) & 0x3F)));
		out.push_back(static_cast<char>(0x80 | (c & 0x3F)));
	} else {
		out.push_back(static_cast<char>(0xF0 | (c >> 18)));
		out.push_back(static_cast<char>(0x80 | ((c >> 12) & 0x3F)));
		out.push_back(static_cast<char>(0x80 | ((c >> 6) & 0x3F)));
		out.push_back(static_cast<char>(0x80 | (c & 0x3F)));
	}
}

// Character.isSpaceChar for the Zs category (what \p{Zs} matches), from the
// Unicode general category: the exact set Java 21 has.
bool isZs(jchar cp) {
	if (cp == 0x20 || cp == 0xA0 || cp == 0x1680 || cp == 0x202F ||
	    cp == 0x205F || cp == 0x3000)
		return true;
	return cp >= 0x2000 && cp <= 0x200A;
}

// Java's str.split("(?<=\\p{Zs})", 0): cut AFTER every Zs code point, then
// drop trailing empty strings. An empty input yields one empty string
// (String::split's early return, mirrored from java_string.cpp).
std::vector<std::string> splitAfterZs(const std::string& s) {
	std::vector<std::string> out;
	if (s.empty()) {
		out.push_back(std::string());
		return out;
	}
	size_t start = 0;
	size_t i = 0;
	while (i < s.size()) {
		int len = 0;
		const jchar cp = decodeAt(s, i, &len);
		i += static_cast<size_t>(len);
		if (isZs(cp)) {
			out.push_back(s.substr(start, i - start));
			start = i;
		}
	}
	out.push_back(s.substr(start));
	while (out.size() > 1 && out.back().empty()) out.pop_back();
	return out;
}

// Java String.trim: strip chars <= U+0020 at both ends. In UTF-8 every byte
// of a multi-byte sequence is >= 0x80, so a byte test is exact.
std::string javaTrim(const std::string& s) {
	size_t b = 0;
	size_t e = s.size();
	while (b < e && static_cast<unsigned char>(s[b]) <= 0x20) ++b;
	while (e > b && static_cast<unsigned char>(s[e - 1]) <= 0x20) --e;
	return s.substr(b, e - b);
}

// Java: word.replaceAll(":|[0-9]", "").
std::string stripColonAndDigits(const std::string& s) {
	std::string out;
	out.reserve(s.size());
	for (char c : s) {
		if (c == ':' || (c >= '0' && c <= '9')) continue;
		out += c;
	}
	return out;
}

// Messages.capitalize: upper-case the first code point, keep the rest.
std::string capitalizeFirst(const std::string& s) {
	if (s.empty()) return s;
	int len = 0;
	const jchar cp = decodeAt(s, 0, &len);
	std::string first;
	appendUtf8(first, cp);
	first = asciiUpper(first);
	return first + s.substr(static_cast<size_t>(len));
}

// Words which should not be capitalized in title case, from Messages.java.
bool isNoCapWord(const std::string& word) {
	static const char* const kNoCaps[] = {"a", "an",  "and", "of", "by",
	                                      "to", "the", "x",  "for"};
	const std::string w = stripColonAndDigits(
	    asciiLower(javaTrim(word)));
	for (const char* candidate : kNoCaps) {
		if (w == candidate) return true;
	}
	return false;
}

}  // namespace

void Messages::setLanguageFn(LanguageFn fn) { g_languageFn = fn; }

Messages::LanguageFn Messages::languageFn() { return g_languageFn; }

String Messages::languageCode() {
	const char* code = g_languageFn ? g_languageFn() : nullptr;
	return String(code ? code : "en");
}

bool Messages::lookup(const String& key, String* out) {
	const std::string& k = key.str();
	const int language = currentLanguage();
	for (int bundle = 0; bundle < messagesdata::BUNDLE_COUNT; ++bundle) {
		const messagesdata::Table t =
		    messagesdata::tableFor(language, bundle);
		const messagesdata::Entry* e = findEntry(t, k);
		if (e == nullptr) continue;
		const std::string value(t.blob + e->valueOffset,
		                        static_cast<size_t>(e->valueLength));
		// Messages.getFromBundle treats libGDX's missing-key marker by
		// SHAPE, not identity: "???key???" has length key+6 and contains the
		// key, so a real value of that shape is also skipped. Reproduce it
		// (length counted in code points, as String::length() does).
		if (codePointCount(value) == codePointCount(k) + 6 &&
		    value.find(k) != std::string::npos)
			continue;
		*out = String(value);
		return true;
	}
	return false;
}

String Messages::get(const String& key) {
	return getImpl(nullptr, key, nullptr, 0);
}

String Messages::get(const MessageClass* c, const String& key) {
	return getImpl(c, key, nullptr, 0);
}

String Messages::getImpl(const MessageClass* c, const String& k,
                         const FormatArg* args, size_t count) {
	if (c == nullptr) {
		// Java's get(Class c = null, ...) path: the key is used verbatim.
		String value;
		const String key(asciiLower(k.str()));
		if (!lookup(key, &value)) return String(NO_TEXT_FOUND);
		return count > 0 ? formatArgs(value, args, count) : value;
	}
	// Child classes inherit their parents' text: on a miss, retry with the
	// superclass. The chain ends at null (Java's Object has no superclass).
	for (const MessageClass* cur = c; cur != nullptr; cur = cur->superclass) {
		std::string name(cur->name ? cur->name : "");
		// Java String.replace: every occurrence, not just a leading prefix.
		const size_t prefixLen = std::strlen(kClassPrefix);
		for (size_t at = name.find(kClassPrefix); at != std::string::npos;
		     at = name.find(kClassPrefix, at))
			name.replace(at, prefixLen, "");
		const String key(asciiLower(name + "." + k.str()));
		String value;
		if (!lookup(key, &value)) continue;
		return count > 0 ? formatArgs(value, args, count) : value;
	}
	return String(NO_TEXT_FOUND);
}

String Messages::capitalize(const String& str) {
	return String(capitalizeFirst(str.str()));
}

String Messages::titleCase(const String& str) {
	// English capitalizes every word except a few; every other language uses
	// sentence case (Messages.java).
	if (languageCode().equals("en")) {
		std::string result;
		for (const std::string& word : splitAfterZs(str.str())) {
			if (isNoCapWord(word)) result += word;
			else result += capitalizeFirst(word);
		}
		return String(capitalizeFirst(result));
	}
	return capitalize(str);
}

String Messages::upperCase(const String& str) {
	return String(asciiUpper(str.str()));
}

String Messages::lowerCase(const String& str) {
	return String(asciiLower(str.str()));
}

String Messages::decimalFormat(const String& format, double number) {
	return spd::decimalFormat(format, number, '.');
}

String Messages::decimalFormat(const String& format, double number,
                               jchar decimalSeparator) {
	return spd::decimalFormat(format, number, decimalSeparator);
}

}  // namespace messages
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
