// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.utils.DungeonSeed.
// See DungeonSeed.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/DungeonSeed.h"

#include <limits>
#include <string>

#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace utils {

namespace {

// Java: Long.toString(value, 26) for a non-negative value. Digits are
// 0-9 then a-p, most significant first, and 0 is "0".
std::string toBase26(int64_t value) {
	uint64_t v = static_cast<uint64_t>(value);
	std::string digits;
	do {
		const int d = static_cast<int>(v % 26u);
		digits.push_back(static_cast<char>(d < 10 ? '0' + d : 'a' + (d - 10)));
		v /= 26u;
	} while (v != 0);
	std::string out(digits.rbegin(), digits.rend());
	return out;
}

// Java: Math.pow(26, exponent) for the exact small exponents used here.
int64_t pow26(int exponent) {
	int64_t result = 1;
	for (int i = 0; i < exponent; ++i) {
		result *= 26;
	}
	return result;
}

// Java: code.replaceAll("[-\\s]", "") and input.replaceAll("\\s", "").
// String::replaceAll is a literal replace in this tree (no regex engine), so
// strip the character classes by hand. Java's \s is [ \t\n\x0B\f\r]; all of
// those and '-' are ASCII, so byte-wise removal is exact even for UTF-8 text.
std::string stripChars(const spd::String& in, bool dashes) {
	const std::string& s = in.str();
	std::string out;
	out.reserve(s.size());
	for (char c : s) {
		const bool space = c == ' ' || c == '\t' || c == '\n' || c == '\v' ||
		                   c == '\f' || c == '\r';
		if (space || (dashes && c == '-')) {
			continue;
		}
		out.push_back(c);
	}
	return out;
}

}  // namespace

// Java: public static long randomSeed()
int64_t DungeonSeed::randomSeed() {
	int64_t seed = 0;
	spd::String seedText;
	do {
		seed = watabou::utils::Random::Long(TOTAL_SEEDS);
		seedText = convertToCode(seed);
	} while (seedText.contains("A") || seedText.contains("E") ||
	         seedText.contains("I") || seedText.contains("O") ||
	         seedText.contains("U"));
	return seed;
}

// Java: public static long convertFromCode( String code )
int64_t DungeonSeed::convertFromCode(const spd::String& codeIn) {
	spd::String code = codeIn;
	// If formatted properly, force uppercase (Java: toUpperCase(Locale.ROOT)).
	if (code.length() == 11 && code.charAt(3) == '-' && code.charAt(7) == '-') {
		code = code.toUpperCase();
	}

	// Ignore whitespace characters and dashes.
	code = spd::String(stripChars(code, true));

	if (code.length() != 9) {
		spd::throwJavaException("IllegalArgumentException",
		                        "codes must be 9 A-Z characters.");
	}

	int64_t result = 0;
	for (int i = 8; i >= 0; i--) {
		const jchar c = code.charAt(i);
		if (c > 'Z' || c < 'A') {
			spd::throwJavaException("IllegalArgumentException",
			                        "codes must be 9 A-Z characters.");
		}
		result += static_cast<int64_t>(c - 65) * pow26(8 - i);
	}
	return result;
}

// Java: public static String convertToCode( long seed )
spd::String DungeonSeed::convertToCode(int64_t seed) {
	if (seed < 0 || seed >= TOTAL_SEEDS) {
		spd::throwJavaException(
		    "IllegalArgumentException",
		    "seeds must be within the range [0, TOTAL_SEEDS)");
	}

	// This almost gives us the right answer, but it is 0-p instead of A-Z.
	const std::string interrim = toBase26(seed);
	std::string result;

	// So we convert.
	for (int i = 0; i < 9; i++) {
		if (i < static_cast<int>(interrim.length())) {
			char c = interrim[static_cast<std::size_t>(i)];
			if (c <= '9') {
				c = static_cast<char>(c + 17);  // 0-9 -> A-J
			} else {
				c = static_cast<char>(c - 22);  // a-p -> K-Z
			}
			result.push_back(c);
		} else {
			result.insert(0, 1, 'A');  // pad with A until length 9
		}
	}

	// Insert dashes for readability.
	result.insert(3, 1, '-');
	result.insert(7, 1, '-');

	return spd::String(result);
}

// Java: public static long convertFromText( String inputText )
int64_t DungeonSeed::convertFromText(const spd::String& inputText) {
	if (inputText.isEmpty()) {
		return -1;
	}

	// First see if input is a seed code, use that format if it is.
	if (isCode(inputText)) {
		return convertFromCode(inputText);
	}

	// Then see if input is a number (ignoring spaces), if so parse as a long
	// seed (with overflow).
	const spd::String numeric(stripChars(inputText, false));
	int64_t parsed = 0;
	if (tryParseLong(numeric, parsed)) {
		return parsed % TOTAL_SEEDS;
	}

	// Finally, if the user entered unformatted text, convert it to a long seed
	// equivalent: the same shape as String.hashCode, but with long overflow.
	uint64_t total = 0;
	for (jchar c : inputText.toCharArray()) {
		total = total * 31u + static_cast<uint64_t>(c);
	}
	int64_t signedTotal = static_cast<int64_t>(total);
	if (signedTotal < 0) {
		signedTotal += std::numeric_limits<int64_t>::max();
	}
	return signedTotal % TOTAL_SEEDS;
}

// Java: public static String formatText( String inputText )
spd::String DungeonSeed::formatText(const spd::String& inputText) {
	if (isCode(inputText)) {
		return convertToCode(convertFromCode(inputText));
	}
	return inputText;
}

// Port-only: the predicate of the first try/catch in convertFromText. Java's
// convertFromCode accepts dashes/whitespace anywhere and then requires 9 A-Z.
bool DungeonSeed::isCode(const spd::String& codeIn) {
	spd::String code = codeIn;
	// convertFromCode uppercases properly formatted codes before validating.
	if (code.length() == 11 && code.charAt(3) == '-' && code.charAt(7) == '-') {
		code = code.toUpperCase();
	}
	const spd::String stripped(stripChars(code, true));
	if (stripped.length() != 9) {
		return false;
	}
	for (int i = 0; i < 9; ++i) {
		const jchar c = stripped.charAt(i);
		if (c < 'A' || c > 'Z') {
			return false;
		}
	}
	return true;
}

// Port-only: java.lang.Long.parseLong as a boolean (Java catches the
// NumberFormatException this stands in for).
bool DungeonSeed::tryParseLong(const spd::String& text, int64_t& out) {
	if (text.isEmpty()) {
		return false;
	}
	int i = 0;
	bool negative = false;
	const jchar first = text.charAt(0);
	if (first == '-' || first == '+') {
		negative = first == '-';
		i = 1;
		if (text.length() == 1) {
			return false;
		}
	}
	uint64_t limit = negative
	                     ? static_cast<uint64_t>(std::numeric_limits<int64_t>::max()) + 1u
	                     : static_cast<uint64_t>(std::numeric_limits<int64_t>::max());
	uint64_t value = 0;
	for (; i < text.length(); ++i) {
		const jchar c = text.charAt(i);
		if (c < '0' || c > '9') {
			return false;
		}
		const uint64_t digit = static_cast<uint64_t>(c - '0');
		if (value > (limit - digit) / 10u) {
			return false;  // overflow: Java throws NumberFormatException
		}
		value = value * 10u + digit;
	}
	if (negative) {
		out = value == static_cast<uint64_t>(std::numeric_limits<int64_t>::max()) + 1u
		          ? std::numeric_limits<int64_t>::min()
		          : -static_cast<int64_t>(value);
	} else {
		out = static_cast<int64_t>(value);
	}
	return true;
}

}  // namespace utils
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
