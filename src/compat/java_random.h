// SPD-MCU -- Java-compatible java.util.Random
// Port of OpenJDK java.util.Random (48-bit LCG), matching Java SE 8/17/21 behaviour
// exactly for every method SPN v4.0.3 uses.
//
// Parity notes:
//  * seed is kept in a uint64_t but only the low 48 bits are ever stored,
//    exactly like java.util.Random's `seed` field.
//  * nextInt(bound) reproduces the power-of-two fast path AND the
//    modulo-rejection loop, including its int32 wrap-around comparison.
//    All wrap-around is done in uint32_t so we never rely on signed overflow
//    (which is UB in C++ and could be "optimised" by the compiler).
//  * nextFloat() = next(24) / (float)(1<<24)   -- float, not double.
//  * No fast-math anywhere: -ffast-math would break nextFloat/nextDouble.
#pragma once

#include <cstdint>

namespace spd {
namespace compat {

// Java's 48-bit LCG constants.
static const uint64_t JAVA_RANDOM_MULTIPLIER = 0x5DEECE66DULL;
static const uint64_t JAVA_RANDOM_ADDEND     = 0xBULL;
static const uint64_t JAVA_RANDOM_MASK       = (1ULL << 48) - 1;

// Documented replacement for `new java.util.Random()`'s
// (seedUniquifier ^ System.nanoTime()) initialisation.
//
// The JDK deliberately makes an unseeded Random unpredictable; reproducing that
// is neither possible nor desirable for a replayable port. Every SPN run that
// must be reproducible goes through Random::pushGenerator(seed), which seeds
// explicitly. This constant is what a *bare* JavaRandom() starts from, so that
// unseeded behaviour is at least deterministic on every platform.
static const int64_t JAVA_RANDOM_DEFAULT_SEED = 0x5DEECE66DLL ^ 0x2545F4914F6CDD1DULL;

class JavaRandom {
public:
	// Equivalent to `new java.util.Random()`: uses JAVA_RANDOM_DEFAULT_SEED
	// rather than nanoTime+uniquifier. See note above.
	JavaRandom();

	// Equivalent to `new java.util.Random(long seed)`. java.util.Random has
	// exactly ONE integer constructor, so this shim must too: a second
	// (uint64_t) overload made `JavaRandom(0LL)` ambiguous on LP64, where
	// int64_t is `long` but 0LL is `long long`. Any integral argument
	// (including uint64_t) converts here; only the low 48 bits matter.
	explicit JavaRandom(int64_t seed);

	// java.util.Random.setSeed(long)
	void setSeed(int64_t seed);

	// protected int next(int bits)
	int32_t next(int bits);

	// public int nextInt()
	int32_t nextInt();

	// public int nextInt(int bound) -- bound must be > 0 (Java throws
	// IllegalArgumentException; we abort via SPN_ASSERT-less plain assert path).
	int32_t nextInt(int32_t bound);

	// public long nextLong()
	int64_t nextLong();

	// public boolean nextBoolean()
	bool nextBoolean();

	// public float nextFloat()  -> [0, 1)
	float nextFloat();

	// public double nextDouble() -> [0, 1)
	double nextDouble();

	// Test/debug hook: the raw 48-bit internal state.
	uint64_t internalState() const { return state_; }

private:
	uint64_t state_;  // only low 48 bits are meaningful
};

}  // namespace compat
}  // namespace spd
