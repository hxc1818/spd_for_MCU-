// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.utils.DungeonSeed
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/utils/DungeonSeed.java
//
// WHAT THIS IS: the seed-codec for run seeds. Seed codes are @@@-@@@-@@@
// (uppercase A-Z), i.e. a base-26 number, so 26^9 = 5,429,503,678,976 seeds
// exist. convertToCode/convertFromCode are exact inverses; randomSeed()
// rejects codes containing vowels so a random seed never reads as a word;
// convertFromText turns arbitrary user text into a seed.
//
// PORT NOTES
//   * No exceptions: Java's IllegalArgumentException/NumberFormatException
//     become spd::throwJavaException(), which logs and aborts -- the same
//     outcome as an uncaught Java exception. Where Java *catches* (the two
//     try/catch blocks in convertFromText/formatText), the port validates
//     first with the same predicates and only calls the throwing function on
//     input that cannot throw.
//   * Java's `long` overflow in convertFromText wraps (two's complement).
//     Signed overflow is UB in C++, so the hash is computed in uint64_t and
//     cast back, which is the same bit pattern Java produces. The one Java
//     detail `if (total < 0) total += Long.MAX_VALUE;` is kept verbatim.
//   * `Math.pow(26, n)` in convertFromCode is exact for the small exponents
//     used (n <= 8), so the port uses an integer power.
#pragma once

#include <cstdint>

#include "compat/compat.h"
#include "compat/java_string.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace utils {

class DungeonSeed {
public:
	// Java: public static long TOTAL_SEEDS = 5429503678976L; (26^9)
	inline static int64_t TOTAL_SEEDS = 5429503678976LL;

	// Java: public static long randomSeed()
	static int64_t randomSeed();

	// Java: public static long convertFromCode( String code )
	static int64_t convertFromCode(const spd::String& code);

	// Java: public static String convertToCode( long seed )
	static spd::String convertToCode(int64_t seed);

	// Java: public static long convertFromText( String inputText )
	static int64_t convertFromText(const spd::String& inputText);

	// Java: public static String formatText( String inputText )
	static spd::String formatText(const spd::String& inputText);

private:
	// Port-only: the predicates Java expresses by catching, so the throwing
	// functions are only reached on valid input.
	static bool isCode(const spd::String& code);
	// Java Long.parseLong semantics (optional sign, digits, int64 range) as a
	// boolean instead of a NumberFormatException.
	static bool tryParseLong(const spd::String& text, int64_t& out);
};

}  // namespace utils
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
