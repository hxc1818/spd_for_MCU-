// SPD C++17 port -- com.watabou.utils.ColorMath (SPN v4.0.3)
//
// Faithful port of
//   shattered-pixel-dungeon/SPD-classes/src/main/java/com/watabou/utils/ColorMath.java
//
// Colours are packed 0xRRGGBB ints (no alpha channel in this class). All the
// float maths stays float, and every `(int)` cast on a float result is Java's
// saturating narrowing conversion -- written explicitly as javaFtoi().
#pragma once

#include <cstdint>
#include <initializer_list>
#include <vector>

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace utils {

class ColorMath {
public:
	// Java: public static int interpolate( int A, int B, float p )
	//
	//   int ra = A >> 16;            <- arithmetic shift, keeps any high bits
	//   int ga = (A >> 8) & 0xFF;
	//   int ba = A & 0xFF;
	//   float p1 = 1 - p;            <- `1 - p` promotes to float
	//   int r = (int)(p1 * ra + p * rb);
	//   return (r << 16) + (g << 8) + b;
	//
	// The `A >> 16` without masking, and the `+` instead of `|`, are preserved
	// (they only differ if the caller passes junk above bit 23).
	static int interpolate(int A, int B, float p);

	// Java: public static int interpolate( float p, int... colors )
	//
	// Varargs become an explicit count + pointer; `colors.length` becomes
	// `count`. Two behaviours preserved verbatim:
	//   * `segment = (int)((colors.length-1) * p)` -- the product is
	//     `(int * float)` so it is a FLOAT multiply (int promoted to float), then
	//     truncated. Do not "simplify" to int arithmetic: for large `count` the
	//     float rounding differs from the int result.
	//   * `(p * (colors.length - 1)) % 1` -- Java's `%` on a float is a
	//     floating-point remainder (std::fmod), not an integer modulo, and can
	//     return a value with the sign of the dividend.
	static int interpolate(float p, const int* colors, int count);

	// HAZARD GUARD, not part of the Java API.
	//
	// In Java, `interpolate(0.5f, 0xFF0000, 0x00FF00)` cannot bind to
	// interpolate(int,int,float) because Java has no implicit float->int
	// narrowing, so only the vararg overload is applicable. In C++ the
	// conversion IS implicit, so the same text would silently select
	// (int A, int B, float p) with the arguments *reversed* -- a wrong colour
	// that compiles. Deleting this overload makes that mistake a compile error
	// and forces the correct spelling `interpolate(p, {a, b})`.
	static int interpolate(float p, int a, int b) = delete;

	// Convenience for the common literal form
	// `ColorMath.interpolate(p, 0xFF0000, 0x00FF00, ...)` -> `interpolate(p, {...})`.
	static int interpolate(float p, std::initializer_list<int> colors);

	// For the call site that passes a pre-built array:
	//   StatusPane.java:337  ColorMath.interpolate(warning, warningColors)
	// where warningColors is `int[]`. Java passes the array to the vararg
	// parameter directly (no copying), which this mirrors.
	static int interpolate(float p, const std::vector<int>& colors);

	// Java: public static int random( int a, int b )
	//   return interpolate( a, b, Random.Float() );
	// Consumes one draw from the generator stack. The already-ported Random lives
	// in spd::game::watabou (its Java package is the same com.watabou.utils, but
	// the first port landed it at that path); named fully so there is no doubt
	// which generator is consumed.
	static int random(int a, int b);
};

}  // namespace utils
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
