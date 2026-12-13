// SPD-MCU -- port of com.watabou.utils.Random (SPN v4.0.3)
//
// Faithful port of shattered-pixel-dungeon
// SPD-classes/src/main/java/com/watabou/utils/Random.java
//
// The Java class keeps a *stack* of java.util.Random generators. The top of the
// stack (Java: ArrayDeque.peekFirst / push) is what new numbers come from; the
// bottom (peekLast) is the always-present base generator, created unseeded, and
// is used when a caller explicitly asks for "pure random" via the
// Generator::Base overloads.
//
// Java spells that choice as a boolean (`useGeneratorStack`). A `bool`
// parameter cannot be used here: on 32-bit ARM `int32_t` is `long`, so
// `Int(2)` would convert `int`->`long` (integral conversion) and
// `int`->`bool` (boolean conversion), both rank Conversion, and the call is
// ambiguous. Hosts where `int32_t` is `int` (LP64/LLP64, and ILP32 targets
// like x86) compile it by accident, which is exactly the kind of breakage CI
// has to catch on the MCU. Naming the choice with a scoped enum keeps `Int(2)`
// and `Int(n)` unambiguous for every integer type.
//
// Design notes for the port:
//  * Deliberately self-contained: only std::vector/std::pair/stdint. It does NOT
//    include src/compat/ArrayList.h etc. so that it compiles and tests
//    independently of the other compat work.
//  * No exceptions, no RTTI, no fast-math (float determinism).
//  * Every arithmetic detail that affects output is preserved: float (not
//    double) intermediates in NormalFloat / NormalIntRange / InvNormalIntRange,
//    Java's `(int)` truncation, the `max <= 0 -> 0` guard in Int(max).
#pragma once

#include <cstdint>
#include <utility>
#include <vector>

#include "compat/java_random.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace utils {

class Random {
public:
	// Java's `boolean useGeneratorStack`: which end of the generator stack a
	// draw comes from. See the header note for why this is not a plain bool.
	enum class Generator { Stack, Base };

	// ---------------------------------------------------------------------
	// Generator stack
	// ---------------------------------------------------------------------
	//
	// Java calls resetGenerators() from a static initialiser, so the stack
	// exists before any use. Same here: the stack is a function-local static.

	// Replaces the whole stack with a single unseeded base generator.
	static void resetGenerators();

	// Pushes a new unseeded generator on top.
	static void pushGenerator();

	// Pushes a new generator seeded with scrambleSeed(seed).
	static void pushGenerator(int64_t seed);

	// Pops the top generator. Popping the last one is an error in Java
	// (reportException, stack left untouched). Same here: the handler is
	// invoked and the stack is NOT popped.
	static void popGenerator();

	// Current stack depth (test hook; 1 == only the base generator).
	static size_t generatorDepth();

	// MX3 by Jon Maiga (jonkagstrom.com), CC0.
	// Java: private static long scrambleSeed(long). Exposed for the oracle.
	static int64_t scrambleSeed(int64_t seed);

	// Error sink standing in for Game.reportException(). Java logs and
	// continues; the default handler writes one line to stderr and continues.
	// Set to a no-op in tests that deliberately exercise the error path.
	// `message` is a static string; `fatal` distinguishes hard contract
	// violations (bound <= 0 in nextInt) from recoverable ones.
	typedef void (*ErrorHandler)(const char* message, bool fatal);
	static void setErrorHandler(ErrorHandler handler);

	// ---------------------------------------------------------------------
	// Floats
	// ---------------------------------------------------------------------

	// [0, 1)
	static float Float();
	static float Float(Generator generator);
	// [0, max)
	static float Float(float max);
	// [min, max)
	static float Float(float min, float max);

	// Triangular on [min, max). Two draws.
	// Java: min + ((Float(max-min) + Float(max-min)) / 2f)
	static float NormalFloat(float min, float max);

	// ---------------------------------------------------------------------
	// Ints
	// ---------------------------------------------------------------------

	// [-2^31, 2^31)
	static int32_t Int();
	static int32_t Int(Generator generator);
	// [0, max); returns 0 for max <= 0
	static int32_t Int(int32_t max);
	static int32_t Int(int32_t max, Generator generator);
	// [min, max)
	static int32_t Int(int32_t min, int32_t max);
	// [min, max] (inclusive both ends)
	static int32_t IntRange(int32_t min, int32_t max);

	// Triangular on [min, max], peak at the middle. Two draws.
	// Java: min + (int)((Float() + Float()) * (max - min + 1) / 2f)
	static int32_t NormalIntRange(int32_t min, int32_t max);

	// Inverse triangular on [min, max], trough at the middle. Two draws.
	static int32_t InvNormalIntRange(int32_t min, int32_t max);

	// ---------------------------------------------------------------------
	// Longs
	// ---------------------------------------------------------------------

	// [-2^63, 2^63)
	static int64_t Long();
	static int64_t Long(Generator generator);
	// [0, max). Java: result = Long(); if (result < 0) result += Long.MAX_VALUE;
	//              return result % max;
	static int64_t Long(int64_t max);

	// ---------------------------------------------------------------------
	// Weighted choice
	// ---------------------------------------------------------------------

	// Index from weights; negative weights are treated as 0.
	// Returns -1 when the sum is <= 0 or when the loop falls through.
	static int chances(const float* weights, int length);
	static int chances(const std::vector<float>& weights);

	// Weighted key choice.
	//
	// DATA-FORMAT HAZARD: Java takes a HashMap and iterates
	// keySet().toArray(), i.e. *Java HashMap bucket order*, not insertion
	// order. To be bit-exact for any given save/seed the key order you pass
	// here must match what Java would produce for the same HashMap. Callers
	// that build the map themselves in a fixed order are safe and
	// deterministic; a caller that wants exact parity with a Java-built
	// HashMap must order the pairs the way that HashMap would iterate.
	// This is documented rather than emulated (same decision the save code
	// reached: semantic, not byte, equivalence). Returns a pointer to the
	// chosen key's .first, or nullptr when sum <= 0.
	template <typename K>
	static const K* chances(const std::vector<std::pair<K, float>>& weights);

	// Random index in [0, size)
	static int index(size_t size);

	// Uniform element. Returns nullptr / the caller must not pass an empty
	// array (Java would throw ArrayIndexOutOfBounds).
	template <typename T>
	static T& oneOf(T* array, size_t length);
	template <typename T>
	static T& element(T* array, size_t length);
	template <typename T>
	static T& element(T* array, size_t length, size_t max);
	template <typename T>
	static const T* element(const std::vector<T>& v);

	// ---------------------------------------------------------------------
	// Shuffle
	// ---------------------------------------------------------------------

	// Java: Collections.shuffle(list, generators.peek()) -- top of stack.
	// Fisher-Yates, backwards, exactly as java.util.Collections.shuffle.
	template <typename T>
	static void shuffle(std::vector<T>& list);

	// SPN's own shuffles: forward loop, j = Int(i, len), swap.
	static void shuffle(int32_t* array, size_t length);
	template <typename T>
	static void shuffle(T* array, size_t length);
	// Keeps two parallel arrays in step.
	template <typename U, typename V>
	static void shuffle(U* u, V* v, size_t length);

private:
	// Top of stack (Java peekFirst): what new numbers come from.
	static compat::JavaRandom& top();
	// Bottom of stack (Java peekLast): the base generator.
	static compat::JavaRandom& base();
	// Java: generators.peek() -- same as peekFirst, used by shuffle(List).
	static compat::JavaRandom& peek();

	static std::vector<compat::JavaRandom>& stack();
	static void reportError(const char* message, bool fatal);
};

// ---------------------------------------------------------------------------
// Template implementations
// ---------------------------------------------------------------------------

template <typename K>
const K* Random::chances(const std::vector<std::pair<K, float>>& weights) {
	const size_t size = weights.size();

	// Java sums *all* the weights (including negatives) for the `sum <= 0`
	// early-out, but `sum <= 0` compares the raw sum.
	float sum = 0;
	for (size_t i = 0; i < size; i++) {
		sum += weights[i].second;
	}
	if (sum <= 0) {
		return nullptr;
	}

	float value = Float(sum);

	// Java: sum = probs[0]; loop { if (value < sum) return values[i];
	//                              sum += probs[i + 1]; }
	// The i+1 read runs past the end on the final iteration in Java too
	// (an ArrayIndexOutOfBoundsException if value never got below sum);
	// it cannot happen for a well-formed sum, so guard instead of reading OOB.
	if (size == 0) {
		return nullptr;
	}
	sum = weights[0].second;
	for (size_t i = 0; i < size; i++) {
		if (value < sum) {
			return &weights[i].first;
		}
		if (i + 1 >= size) {
			break;
		}
		sum += weights[i + 1].second;
	}
	return nullptr;
}

template <typename T>
T& Random::oneOf(T* array, size_t length) {
	return array[Int(static_cast<int32_t>(length))];
}

template <typename T>
T& Random::element(T* array, size_t length) {
	return element(array, length, length);
}

template <typename T>
T& Random::element(T* array, size_t length, size_t max) {
	(void)length;
	return array[Int(static_cast<int32_t>(max))];
}

template <typename T>
const T* Random::element(const std::vector<T>& v) {
	const size_t size = v.size();
	if (size == 0) {
		return nullptr;
	}
	return &v[static_cast<size_t>(Int(static_cast<int32_t>(size)))];
}

template <typename T>
void Random::shuffle(std::vector<T>& list) {
	// java.util.Collections.shuffle(List, Random):
	//   for (int i = size; i > 1; i--) swap(list, i-1, rnd.nextInt(i));
	compat::JavaRandom& r = peek();
	for (size_t i = list.size(); i > 1; i--) {
		const int32_t j = r.nextInt(static_cast<int32_t>(i));
		if (static_cast<size_t>(j) != i - 1) {
			T t = list[i - 1];
			list[i - 1] = list[static_cast<size_t>(j)];
			list[static_cast<size_t>(j)] = t;
		}
	}
}

template <typename T>
void Random::shuffle(T* array, size_t length) {
	for (size_t i = 0; i + 1 < length; i++) {
		const int32_t j = Int(static_cast<int32_t>(i), static_cast<int32_t>(length));
		if (static_cast<size_t>(j) != i) {
			T t = array[i];
			array[i] = array[static_cast<size_t>(j)];
			array[static_cast<size_t>(j)] = t;
		}
	}
}

template <typename U, typename V>
void Random::shuffle(U* u, V* v, size_t length) {
	for (size_t i = 0; i + 1 < length; i++) {
		const int32_t j = Int(static_cast<int32_t>(i), static_cast<int32_t>(length));
		if (static_cast<size_t>(j) != i) {
			U ut = u[i];
			u[i] = u[static_cast<size_t>(j)];
			u[static_cast<size_t>(j)] = ut;
			V vt = v[i];
			v[i] = v[static_cast<size_t>(j)];
			v[static_cast<size_t>(j)] = vt;
		}
	}
}

}  // namespace utils
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
