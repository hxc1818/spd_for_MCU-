// SPD-MCU -- port of com.watabou.utils.Random (SPN v4.0.3). See Random.h.
#include "Random.h"

#include <cmath>
#include <cstdio>
#include <cstring>

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace utils {

// ---------------------------------------------------------------------------
// Java numeric helpers
// ---------------------------------------------------------------------------

namespace {

// Java's narrowing primitive conversion float -> int is *saturating*:
// NaN -> 0, out-of-range clamps to Integer.MIN/MAX_VALUE, otherwise it
// truncates toward zero. A plain static_cast<int32_t>(float) is UB outside the
// representable range, so go through this everywhere a Java `(int)` cast on a
// float appears.
inline int32_t javaFtoi(float f) {
	if (f != f) return 0;  // NaN
	if (f >= 2147483647.0f) return INT32_MAX;
	if (f <= -2147483648.0f) return INT32_MIN;
	return static_cast<int32_t>(f);
}

// Java's narrowing conversion long -> int keeps the low 32 bits.
inline int32_t javaLtoi(int64_t v) {
	return static_cast<int32_t>(static_cast<uint32_t>(static_cast<uint64_t>(v) & 0xFFFFFFFFu));
}

// Java's `Math.abs(float)`.
inline float javaAbsf(float f) {
	return f < 0.0f ? -f : f;  // NaN -> NaN, -0.0f -> 0.0f, as Java
}

// Two's-complement wrapping int32 add, without signed-overflow UB.
inline int32_t wrapAdd(int32_t a, int32_t b) {
	return static_cast<int32_t>(static_cast<uint32_t>(a) + static_cast<uint32_t>(b));
}

// Two's-complement wrapping int32 subtract.
inline int32_t wrapSub(int32_t a, int32_t b) {
	return static_cast<int32_t>(static_cast<uint32_t>(a) - static_cast<uint32_t>(b));
}

// Java's Math.max(0, w) for a float w. Java's Math.max propagates NaN
// (unlike IEEE fmax), and -0.0f is not > 0 so it clamps to +0.0f.
inline float javaMaxZero(float w) {
	if (w != w) return w;              // NaN propagates
	return (w > 0.0f) ? w : 0.0f;
}

}  // namespace

// ---------------------------------------------------------------------------
// Error reporting (stands in for Game.reportException)
// ---------------------------------------------------------------------------

namespace {
void defaultErrorHandler(const char* message, bool fatal) {
	// Java's Game.reportException logs and continues; a fatal contract
	// violation is logged the same way (the stack is left consistent either
	// way, so continuing is safe).
	std::fprintf(stderr, "[Random] %s%s\n", fatal ? "FATAL: " : "", message);
}
Random::ErrorHandler g_errorHandler = &defaultErrorHandler;
}  // namespace

void Random::setErrorHandler(ErrorHandler handler) {
	g_errorHandler = handler ? handler : &defaultErrorHandler;
}

void Random::reportError(const char* message, bool fatal) {
	if (g_errorHandler) g_errorHandler(message, fatal);
}

// ---------------------------------------------------------------------------
// Generator stack
// ---------------------------------------------------------------------------
//
// Representation: std::vector where back() is the Java *top* of the stack
// (peekFirst / push target) and front() is the base generator (peekLast).
// Java's ArrayDeque.push == addFirst, so top == newest.
//
// Java is `synchronized`; the port targets a single-threaded MCU game loop, so
// no locking. If a threaded build ever appears this needs a mutex.

std::vector<compat::JavaRandom>& Random::stack() {
	// Function-local static == Java's static initialiser:
	//   static { resetGenerators(); }
	static std::vector<compat::JavaRandom> s_stack = [] {
		std::vector<compat::JavaRandom> v;
		v.push_back(compat::JavaRandom());  // base generator, unseeded
		return v;
	}();
	return s_stack;
}

compat::JavaRandom& Random::top() {
	return stack().back();
}

compat::JavaRandom& Random::base() {
	return stack().front();
}

compat::JavaRandom& Random::peek() {
	return stack().back();
}

void Random::resetGenerators() {
	std::vector<compat::JavaRandom>& s = stack();
	s.clear();
	s.push_back(compat::JavaRandom());
}

void Random::pushGenerator() {
	stack().push_back(compat::JavaRandom());
}

void Random::pushGenerator(int64_t seed) {
	stack().push_back(compat::JavaRandom(scrambleSeed(seed)));
}

void Random::popGenerator() {
	std::vector<compat::JavaRandom>& s = stack();
	if (s.size() == 1) {
		reportError("tried to pop the last random number generator!", false);
	} else {
		s.pop_back();
	}
}

size_t Random::generatorDepth() {
	return stack().size();
}

// MX3 by Jon Maiga (jonkagstrom.com), CC0.
//
// Java: seed ^= seed >>> 32; seed *= K; seed ^= seed >>> 29; seed *= K;
//       seed ^= seed >>> 32; seed *= K; seed ^= seed >>> 29;
//
// `>>>` on a long is an unsigned (logical) 64-bit shift, and `^=`/`*=` wrap.
// Both are done in uint64_t so nothing is UB and nothing sign-extends.
int64_t Random::scrambleSeed(int64_t seed) {
	static const uint64_t K = 0xbea225f9eb34556dULL;
	uint64_t s = static_cast<uint64_t>(seed);
	s ^= s >> 32;
	s *= K;
	s ^= s >> 29;
	s *= K;
	s ^= s >> 32;
	s *= K;
	s ^= s >> 29;
	return static_cast<int64_t>(s);
}

// ---------------------------------------------------------------------------
// Floats
// ---------------------------------------------------------------------------

float Random::Float() {
	return top().nextFloat();
}

float Random::Float(Generator generator) {
	return generator == Generator::Stack ? top().nextFloat() : base().nextFloat();
}

float Random::Float(float max) {
	return Float() * max;
}

float Random::Float(float min, float max) {
	return min + Float(max - min);
}

float Random::NormalFloat(float min, float max) {
	// Java: min + ((Float(max - min) + Float(max - min)) / 2f)
	// Java evaluates the two Float calls left to right; the operands of `+`
	// are unsequenced in C++, so sequence the draws.
	const float roll1 = Float(max - min);
	const float roll2 = Float(max - min);
	return min + ((roll1 + roll2) / 2.0f);
}

// ---------------------------------------------------------------------------
// Ints
// ---------------------------------------------------------------------------

int32_t Random::Int() {
	return top().nextInt();
}

int32_t Random::Int(Generator generator) {
	return generator == Generator::Stack ? top().nextInt() : base().nextInt();
}

int32_t Random::Int(int32_t max) {
	return Int(max, Generator::Stack);
}

int32_t Random::Int(int32_t max, Generator generator) {
	if (max <= 0) return 0;
	return generator == Generator::Stack ? top().nextInt(max) : base().nextInt(max);
}

int32_t Random::Int(int32_t min, int32_t max) {
	// Java: min + Int(max - min); the subtraction wraps like Java's int.
	return wrapAdd(min, Int(wrapSub(max, min)));
}

int32_t Random::IntRange(int32_t min, int32_t max) {
	// Java: min + Int(max - min + 1)
	return wrapAdd(min, Int(wrapAdd(wrapSub(max, min), 1)));
}

int32_t Random::NormalIntRange(int32_t min, int32_t max) {
	// Java: min + (int)((Float() + Float()) * (max - min + 1) / 2f)
	// Float (not double) throughout, and (int) is Java's saturating cast.
	const float span = static_cast<float>(wrapAdd(wrapSub(max, min), 1));
	// Java draws the two Float()s left to right; C++ leaves the order of the
	// `+` operands unspecified, so sequence the draws.
	const float roll1 = Float();
	const float roll2 = Float();
	const float v = (roll1 + roll2) * span / 2.0f;
	return wrapAdd(min, javaFtoi(v));
}

int32_t Random::InvNormalIntRange(int32_t min, int32_t max) {
	// Java:
	//   float roll1 = Float(), roll2 = Float();
	//   if (Math.abs(roll1-0.5f) >= Math.abs(roll2-0.5f))
	//       return min + (int)(roll1*(max - min + 1));
	//   else
	//       return min + (int)(roll2*(max - min + 1));
	const float roll1 = Float();
	const float roll2 = Float();
	const float span = static_cast<float>(wrapAdd(wrapSub(max, min), 1));
	if (javaAbsf(roll1 - 0.5f) >= javaAbsf(roll2 - 0.5f)) {
		return wrapAdd(min, javaFtoi(roll1 * span));
	}
	return wrapAdd(min, javaFtoi(roll2 * span));
}

// ---------------------------------------------------------------------------
// Longs
// ---------------------------------------------------------------------------

int64_t Random::Long() {
	return top().nextLong();
}

int64_t Random::Long(Generator generator) {
	return generator == Generator::Stack ? top().nextLong() : base().nextLong();
}

int64_t Random::Long(int64_t max) {
	// Java: long result = Long();
	//       if (result < 0) result += Long.MAX_VALUE;
	//       return result % max;
	// The `+= MaxValue` can still leave -1 (when result == Long.MIN_VALUE),
	// and `%` can then return -1; that is Java behaviour and is preserved.
	// `max <= 0` would be an ArithmeticException in Java; guarded here.
	if (max == 0) {
		reportError("Random::Long(max) called with max == 0", true);
		return 0;
	}
	int64_t result = Long();
	if (result < 0) {
		result += INT64_MAX;
	}
	return result % max;
}

// ---------------------------------------------------------------------------
// Weighted choice
// ---------------------------------------------------------------------------

int Random::chances(const float* weights, int length) {
	if (weights == nullptr || length <= 0) return -1;

	// First pass sums max(0, w), exactly as Java.
	float sum = 0;
	for (int i = 0; i < length; i++) {
		const float w = weights[i];
		sum += javaMaxZero(w);
	}
	if (sum <= 0) {
		return -1;
	}

	const float value = Float(sum);
	sum = 0;
	for (int i = 0; i < length; i++) {
		const float w = weights[i];
		sum += javaMaxZero(w);
		if (value < sum) {
			return i;
		}
	}
	return -1;
}

int Random::chances(const std::vector<float>& weights) {
	return chances(weights.empty() ? nullptr : weights.data(),
	               static_cast<int>(weights.size()));
}

int Random::index(size_t size) {
	return Int(static_cast<int32_t>(size));
}

// ---------------------------------------------------------------------------
// Shuffle
// ---------------------------------------------------------------------------

void Random::shuffle(int32_t* array, size_t length) {
	if (array == nullptr) return;
	for (size_t i = 0; i + 1 < length; i++) {
		const int32_t j = Int(static_cast<int32_t>(i), static_cast<int32_t>(length));
		if (static_cast<size_t>(j) != i) {
			const int32_t t = array[i];
			array[i] = array[static_cast<size_t>(j)];
			array[static_cast<size_t>(j)] = t;
		}
	}
}

}  // namespace utils
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
