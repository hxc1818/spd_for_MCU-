// SPD-MCU -- Java-compatible java.util.Random implementation.
// See java_random.h for the parity contract.
#include "java_random.h"

namespace spd {
namespace compat {

// ---------------------------------------------------------------------------
// Construction / seeding
// ---------------------------------------------------------------------------

JavaRandom::JavaRandom() {
	setSeed(JAVA_RANDOM_DEFAULT_SEED);
}

JavaRandom::JavaRandom(int64_t seed) {
	setSeed(seed);
}

JavaRandom::JavaRandom(uint64_t seed) {
	setSeed(static_cast<int64_t>(seed));
}

// java.util.Random.setSeed(long):
//   seed = (seed ^ 0x5DEECE66DL) & ((1L << 48) - 1);
// The xor happens on the full 64-bit value and THEN the mask is applied, so
// only the low 48 bits of (seed ^ multiplier) survive. Bit-identical here
// because we re-derive the same value with the same unsigned 64-bit ops.
void JavaRandom::setSeed(int64_t seed) {
	uint64_t s = static_cast<uint64_t>(seed);
	s ^= JAVA_RANDOM_MULTIPLIER;
	state_ = s & JAVA_RANDOM_MASK;
}

// ---------------------------------------------------------------------------
// Core LCG step
// ---------------------------------------------------------------------------

// protected int next(int bits)
//   seed = (seed * 0x5DEECE66DL + 0xBL) & ((1L << 48) - 1);
//   return (int)(seed >>> (48 - bits));
//
// Unsigned 64-bit multiply; we mask straight after, so the truncation to 48
// bits is exactly Java's.  `bits` is only ever 1..32 from Java's own methods.
int32_t JavaRandom::next(int bits) {
	state_ = (state_ * JAVA_RANDOM_MULTIPLIER + JAVA_RANDOM_ADDEND) & JAVA_RANDOM_MASK;
	// Java: seed >>> (48 - bits). Logical (unsigned) shift -- state_ is uint64_t.
	return static_cast<int32_t>(state_ >> (48 - bits));
}

// ---------------------------------------------------------------------------
// nextInt
// ---------------------------------------------------------------------------

// public int nextInt()  -> full 32-bit range, i.e. [INT_MIN, INT_MAX]
int32_t JavaRandom::nextInt() {
	return next(32);
}

// public int nextInt(int bound)
// Exists verbatim from the JDK (including the rejection loop). The loop's
// guard `u - m < 0` is a signed int comparison in Java that relies on
// wrap-around; we perform it in uint32_t and test bit 31 so that no signed
// overflow (UB in C++) is ever evaluated.
int32_t JavaRandom::nextInt(int32_t bound) {
	// Java throws IllegalArgumentException(bound must be positive).
	// The port has no exceptions; SPN never passes bound <= 0 (Random::Int(max)
	// guards it) so this is a hard contract violation -> abort in debug, and
	// a defined harmless value in release.
	if (bound <= 0) {
#if defined(SPD_RANDOM_HARD_ASSERT)
		__builtin_trap();  // never reached in valid runs
#else
		return 0;
#endif
	}

	// Verbatim JDK 21 Random.nextInt(int), lines 555-569 of
	// java.base/java/util/Random.java:
	//
	//   int r = next(31);
	//   int m = bound - 1;
	//   if ((bound & m) == 0)  // i.e., bound is a power of 2
	//       r = (int)((bound * (long)r) >> 31);
	//   else { // reject over-represented candidates
	//       for (int u = r;
	//            u - (r = u % bound) + m < 0;
	//            u = next(31))
	//           ;
	//   }
	//   return r;
	//
	// NOTE: this is the *modulo* rejection loop, NOT the multiply-shift one
	// sometimes quoted from Java 8's javadoc pseudo-code. Verified empirically
	// against JDK 21 on this machine (see tests/random/README.md): with
	// bound=1073741825 the multiply-shift form diverges for ~50% of seeds
	// while this form matches on 2,000,000/2,000,000.
	//
	// `u - r + m < 0` is a signed int expression relying on two's-complement
	// wrap-around; evaluated in uint32_t and tested on the sign bit so we never
	// trigger UB.
	int32_t r = next(31);
	int32_t m = bound - 1;

	if ((bound & m) == 0) {  // bound is a power of two
		r = static_cast<int32_t>(
			static_cast<uint32_t>((static_cast<int64_t>(bound) * static_cast<int64_t>(r)) >> 31));
	} else {
		uint32_t u = static_cast<uint32_t>(r);
		for (;;) {
			// r = u % bound  (both non-negative here, u is a next(31) result)
			r = static_cast<int32_t>(u % static_cast<uint32_t>(bound));
			// Java: u - r + m < 0  <=>  sign bit set
			if (((u - static_cast<uint32_t>(r) + static_cast<uint32_t>(m)) & 0x80000000u) == 0) {
				break;
			}
			u = static_cast<uint32_t>(next(31));
		}
	}

	return r;
}

// ---------------------------------------------------------------------------
// nextLong / nextBoolean
// ---------------------------------------------------------------------------

// public long nextLong()
//   return ((long)(next(32)) << 32) + next(32);
// Both next(32) results are signed Java ints. Convert each directly to uint64_t
// so the conversion sign-extends; the shift and addition then wrap modulo 2^64,
// exactly like Java. In particular, a negative low word must SUBTRACT from the
// high word. Zero-extending it (the previous port) produced a different long
// whenever the low int was negative.
int64_t JavaRandom::nextLong() {
	uint64_t hi = static_cast<uint64_t>(next(32));
	uint64_t lo = static_cast<uint64_t>(next(32));
	return static_cast<int64_t>((hi << 32) + lo);
}

// public boolean nextBoolean()
//   return next(1) != 0;
bool JavaRandom::nextBoolean() {
	return next(1) != 0;
}

// ---------------------------------------------------------------------------
// nextFloat / nextDouble
// ---------------------------------------------------------------------------

// public float nextFloat()
//   return next(24) / ((float)(1 << 24));
// The divisor is a float literal (16777216.0f) and the quotient is float,
// so this must NOT be computed in double precision.
float JavaRandom::nextFloat() {
	return static_cast<float>(next(24)) / static_cast<float>(1 << 24);
}

// public double nextDouble()
//   return (((long)(next(26)) << 27) + next(27)) * 0x1.0p-53;
double JavaRandom::nextDouble() {
	uint64_t hi = static_cast<uint32_t>(next(26));
	uint64_t lo = static_cast<uint32_t>(next(27));
	uint64_t bits = (hi << 27) + lo;
	return static_cast<double>(bits) * (1.0 / 9007199254740992.0);  // 2^-53
}

}  // namespace compat
}  // namespace spd
