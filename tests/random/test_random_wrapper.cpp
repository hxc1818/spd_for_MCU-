// Random wrapper: overload resolution and generator-selection behaviour.
//
// The wrapper used to spell "which end of the generator stack" as a `bool`.
// On 32-bit ARM `int32_t` is `long`, so `Random::Int(2)` was ambiguous between
// `Int(bool)` and `Int(int32_t)` (both conversions rank Conversion). It built
// everywhere int32_t is int, which is why the firmware build caught it.
//
// The calls below deliberately use several argument types: each one used to be
// a candidate for that ambiguity (`long` and `unsigned` are conversions to both
// `bool` and `int32_t` on every host), so this file fails to compile if the
// overloads ever regress to a boolean parameter.
//
// No gtest: plain checks and a nonzero exit, like the other suites.

#include "game/com/watabou/utils/Random.h"

#include <cmath>
#include <cstdio>
#include <cstdint>

#include "compat/java_random.h"

namespace {

using spd::game::com::watabou::utils::Random;
using spd::compat::JavaRandom;

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const char* what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what);
		++g_failures;
	}
}

}  // namespace

int main() {
	Random::resetGenerators();

	// ---- compile-time proof: none of these may be ambiguous --------------
	// One-argument Int/Float/Long with int, long, unsigned and fixed-width
	// arguments; two-argument Int with two bounds and with a Generator.
	const int32_t iInt = Random::Int(3);
	const int32_t iInt32 = Random::Int(static_cast<int32_t>(3));
	const int32_t iLong = Random::Int(3L);
	const int32_t iUnsigned = Random::Int(3u);
	const int32_t iRange = Random::Int(3, 5);
	const float fFloat = Random::Float(1.0f);
	const float fFloatInt = Random::Float(1);
	const int64_t lLong = Random::Long(7L);
	const int64_t lLongInt = Random::Long(7);

	check(iInt >= 0 && iInt < 3, "Int(int) in range");
	check(iInt32 >= 0 && iInt32 < 3, "Int(int32_t) in range");
	check(iLong >= 0 && iLong < 3, "Int(long) in range");
	check(iUnsigned >= 0 && iUnsigned < 3, "Int(unsigned) in range");
	check(iRange >= 3 && iRange < 5, "Int(min, max) in range");
	check(fFloat >= 0.0f && fFloat < 1.0f, "Float(float) in range");
	check(fFloatInt >= 0.0f && fFloatInt < 1.0f, "Float(int) in range");
	check(lLong >= 0 && lLong < 7, "Long(long) in range");
	check(lLongInt >= 0 && lLongInt < 7, "Long(int) in range");

	// ---- behaviour: Stack draws from the pushed generator, Base from the
	// ---- always-present bottom generator (Java peekFirst / peekLast) -----
	Random::resetGenerators();
	check(Random::generatorDepth() == 1, "one generator after reset");

	const int64_t seed = 0x123456789ABCLL;
	Random::pushGenerator(seed);

	// pushGenerator(seed) stores scrambleSeed(seed); the base is a default
	// JavaRandom. Both sequences are therefore predictable here.
	JavaRandom stackExpected(Random::scrambleSeed(seed));
	JavaRandom baseExpected;

	check(Random::Int(Random::Generator::Stack) == stackExpected.nextInt(),
	      "Int(Stack) matches pushed generator");
	check(Random::Int(Random::Generator::Stack) == stackExpected.nextInt(),
	      "Int(Stack) second draw");
	check(Random::Int(100, Random::Generator::Stack) == stackExpected.nextInt(100),
	      "Int(max, Stack) matches pushed generator");
	check(Random::Float(Random::Generator::Stack) == stackExpected.nextFloat(),
	      "Float(Stack) matches pushed generator");
	check(Random::Long(Random::Generator::Stack) == stackExpected.nextLong(),
	      "Long(Stack) matches pushed generator");

	check(Random::Int(Random::Generator::Base) == baseExpected.nextInt(),
	      "Int(Base) matches bottom generator");
	check(Random::Int(100, Random::Generator::Base) == baseExpected.nextInt(100),
	      "Int(max, Base) matches bottom generator");
	check(Random::Float(Random::Generator::Base) == baseExpected.nextFloat(),
	      "Float(Base) matches bottom generator");
	check(Random::Long(Random::Generator::Base) == baseExpected.nextLong(),
	      "Long(Base) matches bottom generator");

	// The plain (no-Generator) overloads still mean Stack.
	check(Random::Int(100) == stackExpected.nextInt(100),
	      "Int(max) draws from the stack");
	check(Random::Float() == stackExpected.nextFloat(),
	      "Float() draws from the stack");
	check(Random::Long() == stackExpected.nextLong(),
	      "Long() draws from the stack");

	// Invalid bounds keep the Java guard and consume nothing.
	check(Random::Int(0) == 0, "Int(0) returns 0");
	check(Random::Int(-5) == 0, "Int(negative) returns 0");

	if (g_failures == 0) {
		std::printf("random wrapper: %d checks passed\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "random wrapper: %d/%d check(s) failed\n",
	             g_failures, g_checks);
	return 1;
}
