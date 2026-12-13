// SPD C++17 port -- com.watabou.utils.PointF (SPN v4.0.3)
//
// Faithful port of
//   shattered-pixel-dungeon/SPD-classes/src/main/java/com/watabou/utils/PointF.java
//
// Everything is `float`, deliberately. Java's Math.sqrt/cos/sin/atan2 take
// double and the Java source casts the result back to float; that pattern is
// reproduced literally with explicit static_cast<float> so no intermediate
// quietly stays double (level generation and rendering both depend on 32-bit
// float results).
#pragma once

#include <cmath>
#include <cstdint>

#include "game/com/watabou/utils/Point.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace utils {

class PointF {
public:
	// Java: public static final float PI = 3.1415926f;
	//         public static final float PI2 = PI * 2;
	//         public static final float G2R = PI / 180;
	//
	// Written with the same literals: PI is *not* pi, it is the 8-digit literal.
	static constexpr float PI = 3.1415926f;
	static constexpr float PI2 = PI * 2;         // float multiply, as Java
	static constexpr float G2R = PI / 180;       // float divide,   as Java

	// Java: public float x; public float y;
	float x = 0.0f;
	float y = 0.0f;

	PointF() = default;

	// Java: public PointF( float x, float y )
	PointF(float x, float y) : x(x), y(y) {}

	// Java: public PointF( PointF p )
	PointF(const PointF& p) = default;

	// Java: public PointF( Point p ) -- int fields widen to float, exactly.
	explicit PointF(const Point& p) : x(static_cast<float>(p.x)), y(static_cast<float>(p.y)) {}

	// Java: public PointF clone() { return new PointF( this ); }
	PointF clone() const { return PointF(*this); }

	// Java: public PointF scale( float f ) { this.x *= f; this.y *= f; }
	PointF& scale(float f) {
		x *= f;
		y *= f;
		return *this;
	}

	// Java: public PointF invScale( float f ) { this.x /= f; this.y /= f; }
	// Java float division by zero yields +-Infinity/NaN rather than trapping;
	// C++ IEEE-754 float division matches, so no guard is added (the original
	// has none).
	PointF& invScale(float f) {
		x /= f;
		y /= f;
		return *this;
	}

	// Java: public PointF set( float x, float y )
	PointF& set(float x, float y) {
		this->x = x;
		this->y = y;
		return *this;
	}

	// Java: public PointF set( PointF p )
	PointF& set(const PointF& p) {
		this->x = p.x;
		this->y = p.y;
		return *this;
	}

	// Java: public PointF set( float v ) -- both components.
	PointF& set(float v) {
		this->x = v;
		this->y = v;
		return *this;
	}

	// Java: this.x = l * (float)Math.cos( a ); this.y = l * (float)Math.sin( a );
	// cos/sin are computed in double then narrowed to float: same as Java.
	PointF& polar(float a, float l) {
		this->x = l * static_cast<float>(std::cos(static_cast<double>(a)));
		this->y = l * static_cast<float>(std::sin(static_cast<double>(a)));
		return *this;
	}

	// Java: public PointF offset( float dx, float dy )
	PointF& offset(float dx, float dy) {
		x += dx;
		y += dy;
		return *this;
	}

	// Java: public PointF offset( PointF p )
	PointF& offset(const PointF& p) {
		x += p.x;
		y += p.y;
		return *this;
	}

	// Java: public PointF negate()
	PointF& negate() {
		x = -x;
		y = -y;
		return *this;
	}

	// Java: public PointF normalize()
	// Java divides by length() unguarded (a zero-length vector gives NaN
	// components, which the game tolerates); preserved as-is.
	PointF& normalize() {
		const float l = length();
		x /= l;
		y /= l;
		return *this;
	}

	// Java: public Point floor() { return new Point( (int)x, (int)y ); }
	// The (int) returns a java int directly, i.e. a *saturating* narrowing
	// conversion (NaN -> 0), not the plain C++ cast.
	Point floor() const { return Point(javaFtoi(x), javaFtoi(y)); }

	// Java: public boolean isZero()
	bool isZero() const { return x == 0 && y == 0; }

	// Java: public float length() { return (float)Math.sqrt( x * x + y * y ); }
	// Java's x*x is a float multiply (x,y are float fields), so no int overflow
	// here, unlike Point.length(). Kept in float.
	float length() const {
		return static_cast<float>(std::sqrt(static_cast<double>(x * x + y * y)));
	}

	// Java: public static PointF sum( PointF a, PointF b )
	static PointF sum(const PointF& a, const PointF& b) {
		return PointF(a.x + b.x, a.y + b.y);
	}

	// Java: public static PointF diff( PointF a, PointF b )
	static PointF diff(const PointF& a, const PointF& b) {
		return PointF(a.x - b.x, a.y - b.y);
	}

	// Java: public static PointF inter( PointF a, PointF b, float d )
	static PointF inter(const PointF& a, const PointF& b, float d) {
		return PointF(a.x + (b.x - a.x) * d, a.y + (b.y - a.y) * d);
	}

	// Java: public static float distance( PointF a, PointF b )
	static float distance(const PointF& a, const PointF& b) {
		const float dx = a.x - b.x;
		const float dy = a.y - b.y;
		return static_cast<float>(std::sqrt(static_cast<double>(dx * dx + dy * dy)));
	}

	// Java: public static float angle( float x, float y )
	static float angle(float x, float y) {
		return static_cast<float>(std::atan2(static_cast<double>(y), static_cast<double>(x)));
	}

	// Java: public static float angle( PointF start, PointF end )
	static float angle(const PointF& start, const PointF& end) {
		return static_cast<float>(std::atan2(static_cast<double>(end.y - start.y),
		                                     static_cast<double>(end.x - start.x)));
	}

	// Java: public static float angle( Point start, Point end )
	// int subtraction (wrapping in Java, same result in C++ for in-range tiles)
	// then widened to double for atan2. Explicit so the int->double path shows.
	static float angle(const Point& start, const Point& end) {
		return static_cast<float>(std::atan2(static_cast<double>(end.y - start.y),
		                                     static_cast<double>(end.x - start.x)));
	}

	// Java: @Override public boolean equals(Object o)
	//   if (super.equals(o)) return true;                      <- identity
	//   return o instanceof PointF && (((PointF)o).x == x && ((PointF)o).y == y);
	// Identity collapses to "same object" in C++ and is subsumed by the field
	// comparison for a value type, so the observable result is field equality.
	bool equals(const PointF& o) const { return o.x == x && o.y == y; }

private:
	// Java's narrowing primitive conversion float -> int (saturating).
	static int javaFtoi(float f) {
		if (f != f) return 0;  // NaN
		if (f >= 2147483647.0f) return INT32_MAX;
		if (f <= -2147483648.0f) return INT32_MIN;
		return static_cast<int>(f);
	}
};

}  // namespace utils
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
