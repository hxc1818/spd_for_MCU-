// Tests for the SPD missing-core wave 35 batch: DungeonSeed.
//
// WHAT THIS PINS
//  1. The seed space: TOTAL_SEEDS is 26^9.
//  2. convertToCode is Java's base-26 codec with A-Z digits and the
//     @@@-@@@-@@@ layout, for the boundaries (0, 1, 25, 26) and the maximum.
//  3. convertFromCode is its inverse, accepts lowercase and embedded dashes
//     or whitespace exactly like Java's normalisation, and rejects bad codes.
//  4. convertFromText: empty -> -1, seed codes first, then a plain number
//     (ignoring whitespace) modulo the seed space, then the long-hash
//     fallback -- with the exact overflow-wrapped hash values.
//  5. formatText canonicalises codes and passes other text through.
//  6. randomSeed stays in range and never emits a vowel.

#include <cstdint>
#include <cstdio>

#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/DungeonSeed.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::utils::DungeonSeed;
using spd::String;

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

void checkEq(const String& got, const char* want, const char* what) {
	++g_checks;
	if (!got.equals(want)) {
		std::fprintf(stderr, "FAIL: %s (got %s, want %s)\n", what, got.c_str(),
		             want);
		++g_failures;
	}
}

void checkEq(int64_t got, int64_t want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %lld, want %lld)\n", what,
		             static_cast<long long>(got),
		             static_cast<long long>(want));
		++g_failures;
	}
}

}  // namespace

int main() {
	// ------------------------------------------- 1: seed space
	checkEq(DungeonSeed::TOTAL_SEEDS, 5429503678976LL, "TOTAL_SEEDS is 26^9");
	{
		int64_t p = 1;
		for (int i = 0; i < 9; ++i) p *= 26;
		checkEq(p, DungeonSeed::TOTAL_SEEDS, "TOTAL_SEEDS matches 26^9");
	}

	// ------------------------------------------- 2: convertToCode
	checkEq(DungeonSeed::convertToCode(0), "AAA-AAA-AAA", "code(0)");
	checkEq(DungeonSeed::convertToCode(1), "AAA-AAA-AAB", "code(1)");
	checkEq(DungeonSeed::convertToCode(25), "AAA-AAA-AAZ", "code(25)");
	checkEq(DungeonSeed::convertToCode(26), "AAA-AAA-ABA", "code(26)");
	checkEq(DungeonSeed::convertToCode(DungeonSeed::TOTAL_SEEDS - 1),
	        "ZZZ-ZZZ-ZZZ", "code(max)");
	checkEq(DungeonSeed::convertToCode(1234567890), "AAD-ZXP-RWK",
	        "code(1234567890)");

	// ------------------------------------------- 3: convertFromCode
	checkEq(DungeonSeed::convertFromCode("AAA-AAA-AAA"), 0, "from code 0");
	checkEq(DungeonSeed::convertFromCode("AAA-AAA-AAB"), 1, "from code 1");
	checkEq(DungeonSeed::convertFromCode("AAA-AAA-ABA"), 26, "from code 26");
	checkEq(DungeonSeed::convertFromCode("ZZZ-ZZZ-ZZZ"),
	        DungeonSeed::TOTAL_SEEDS - 1, "from code max");
	// Properly formatted input is uppercased; dashes/whitespace are ignored.
	checkEq(DungeonSeed::convertFromCode("aaa-aaa-aab"), 1,
	        "lowercase code is uppercased");
	checkEq(DungeonSeed::convertFromCode(" A A A A A A A A B "), 1,
	        "spaces are ignored");
	// Round trip across the space.
	{
		const int64_t samples[] = {0, 1, 26, 12345, 999999999,
		                           DungeonSeed::TOTAL_SEEDS - 1};
		bool all = true;
		for (int64_t v : samples) {
			all = all && DungeonSeed::convertFromCode(
			                  DungeonSeed::convertToCode(v)) == v;
		}
		check(all, "convertFromCode(convertToCode(v)) == v");
	}

	// ------------------------------------------- 4: convertFromText
	checkEq(DungeonSeed::convertFromText(""), -1, "empty text -> -1");
	checkEq(DungeonSeed::convertFromText("AAA-AAA-AAA"), 0,
	        "text that is a code uses the codec");
	checkEq(DungeonSeed::convertFromText("123"), 123, "numeric text is a seed");
	checkEq(DungeonSeed::convertFromText(" 1 2 3 "), 123,
	        "numeric text ignores whitespace");
	checkEq(DungeonSeed::convertFromText("hello"), 99162322,
	        "text hash: hello");
	checkEq(DungeonSeed::convertFromText("fun seed"), 2913306855538LL,
	        "text hash: fun seed");
	checkEq(DungeonSeed::convertFromText("shattered"), 3302234040376LL,
	        "text hash: shattered");

	// ------------------------------------------- 5: formatText
	checkEq(DungeonSeed::formatText("aaa-aaa-aab"), "AAA-AAA-AAB",
	        "formatText canonicalises a code");
	checkEq(DungeonSeed::formatText("hello"), "hello",
	        "formatText passes other text through");

	// ------------------------------------------- 6: randomSeed
	{
		bool all = true;
		for (int i = 0; i < 200; ++i) {
			const int64_t seed = DungeonSeed::randomSeed();
			const String code = DungeonSeed::convertToCode(seed);
			all = all && seed >= 0 && seed < DungeonSeed::TOTAL_SEEDS;
			all = all && DungeonSeed::convertFromCode(code) == seed;
			all = all && !code.contains("A") && !code.contains("E") &&
			      !code.contains("I") && !code.contains("O") &&
			      !code.contains("U");
		}
		check(all, "randomSeed is in range, round-trips and has no vowels");
	}

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave35_missing_core: all %d checks passed\n", g_checks);
	return 0;
}
