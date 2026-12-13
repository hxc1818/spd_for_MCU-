// SPD C++17 port -- com.watabou.utils.ColorMath (SPN v4.0.3). See ColorMath.h.
#include "game/com/watabou/utils/ColorMath.h"

#include <cassert>
#include <cmath>
#include <cstdint>

#include "compat/compat.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace utils {

namespace {

// Java's narrowing primitive conversion float -> int: NaN -> 0, clamps at the
// int range, otherwise truncates toward zero. A bare static_cast is UB outside
// the representable range, so every Java `(int)` on a float goes through here.
inline int javaFtoi(float f) {
	if (f != f) return 0;
	if (f >= 2147483647.0f) return INT32_MAX;
	if (f <= -2147483648.0f) return INT32_MIN;
	return static_cast<int>(f);
}

// Java's `>>` on int is an *arithmetic* shift: it divides by 2^n rounding toward
// negative infinity (floor), keeping the sign. C++ `>>` on a negative signed
// value is implementation-defined before C++20, so it is spelled out as floor
// division instead of relying on the compiler.
inline int32_t javaShr(int32_t v, int n) {
	const int32_t d = static_cast<int32_t>(1u << n);
	const int32_t q = v / d;              // truncates toward zero
	const int32_t r = v % d;              // sign of the dividend
	return (r < 0) ? (q - 1) : q;         // floor
}

// Java's `<<` on int wraps (two's complement); C++ `<<` on a negative or
// overflowing value is UB. Done in unsigned so the bit pattern is defined.
inline int32_t javaShl(int32_t v, int n) {
	return static_cast<int32_t>(static_cast<uint32_t>(v) << n);
}

// Java's int `+` wraps rather than trapping.
inline int32_t javaAdd(int32_t a, int32_t b) {
	return static_cast<int32_t>(static_cast<uint32_t>(a) + static_cast<uint32_t>(b));
}

}  // namespace

int ColorMath::interpolate(int A, int B, float p) {
	if (p <= 0) {
		return A;
	} else if (p >= 1) {
		return B;
	}

	const int ra = javaShr(A, 16);
	const int ga = javaShr(A, 8) & 0xFF;
	const int ba = A & 0xFF;

	const int rb = javaShr(B, 16);
	const int gb = javaShr(B, 8) & 0xFF;
	const int bb = B & 0xFF;

	// `1 - p`: the int literal 1 promotes to float, so this is 1.0f - p.
	const float p1 = 1.0f - p;

	// p1 * ra is float * int -> float (int widens), then truncated by (int).
	const int r = javaFtoi(p1 * static_cast<float>(ra) + p * static_cast<float>(rb));
	const int g = javaFtoi(p1 * static_cast<float>(ga) + p * static_cast<float>(gb));
	const int b = javaFtoi(p1 * static_cast<float>(ba) + p * static_cast<float>(bb));

	return javaAdd(javaAdd(javaShl(r, 16), javaShl(g, 8)), b);
}

int ColorMath::interpolate(float p, const int* colors, int count) {
	// Java would raise ArrayIndexOutOfBoundsException for a null/empty array;
	// there is no catching here, so assert. Callers in the game pass literals.
	if (colors == nullptr || count < 1) {
		SPD_ASSERT(false, "ColorMath.interpolate: empty colour array");
		return 0;
	}

	if (p <= 0) {
		return colors[0];
	} else if (p >= 1) {
		return colors[count - 1];
	}

	// Java: int segment = (int)((colors.length-1) * p);
	// `(int) * (float)` promotes the int to float, so this is a FLOAT multiply
	// followed by truncation -- deliberately not integer arithmetic.
	const int segment = javaFtoi(static_cast<float>(count - 1) * p);

	// Java: interpolate( colors[segment], colors[segment+1],
	//                    (p * (colors.length - 1)) % 1 )
	// For p in (0,1) segment <= count-2 unless floating-point rounding pushes it
	// to count-1; Java would then fault. Guard rather than read out of bounds,
	// because a port bug must not become memory corruption.
	if (segment < 0 || segment + 1 >= count) {
		SPD_ASSERT(false, "ColorMath.interpolate: segment out of range");
		return colors[0];
	}

	// `% 1` on a Java float is a floating-point remainder (sign of the dividend),
	// i.e. std::fmod, not an integer modulo.
	const float frac = std::fmod(p * static_cast<float>(count - 1), 1.0f);
	return interpolate(colors[segment], colors[segment + 1], frac);
}

int ColorMath::interpolate(float p, std::initializer_list<int> colors) {
	return interpolate(p, colors.begin(), static_cast<int>(colors.size()));
}

int ColorMath::interpolate(float p, const std::vector<int>& colors) {
	return interpolate(p, colors.empty() ? nullptr : colors.data(),
	                   static_cast<int>(colors.size()));
}

int ColorMath::random(int a, int b) {
	return interpolate(a, b, ::spd::game::com::watabou::utils::Random::Float());
}

}  // namespace utils
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
