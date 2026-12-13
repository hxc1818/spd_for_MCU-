// SPD C++17 port -- com.watabou.utils.Point (SPN v4.0.3)
//
// Faithful port of
//   shattered-pixel-dungeon/SPD-classes/src/main/java/com/watabou/utils/Point.java
//
// It is a small value type: Java's clone() returns new Point(this), so the C++
// type is simply copyable and clone() is a value-returning convenience.
#pragma once

#include <cmath>
#include <cstdint>

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace utils {

class Point {
public:
	// Java: public int x; public int y;
	int x = 0;
	int y = 0;

	Point() = default;

	// Java: public Point( int x, int y )
	Point(int x, int y) : x(x), y(y) {}

	// Java: public Point( Point p )
	Point(const Point& p) = default;

	// Java: public Point set( int x, int y )
	Point& set(int x, int y) {
		this->x = x;
		this->y = y;
		return *this;
	}

	// Java: public Point set( Point p )
	Point& set(const Point& p) {
		x = p.x;
		y = p.y;
		return *this;
	}

	// Java: public Point clone() { return new Point( this ); }
	Point clone() const { return Point(*this); }

	// Java: public Point scale( float f ) { this.x *= f; this.y *= f; }
	//
	// `int *= float` in Java is `x = x * (int-equal-to-x promoted to float)` and
	// then a *narrowing* assignment (JLS 15.26.2), i.e. truncation toward zero,
	// saturating for NaN/out-of-range. Written out explicitly so the Java
	// semantics are visible and not dependent on C++'s compound-assignment
	// conversion.
	Point& scale(float f) {
		x = javaFtoi(static_cast<float>(x) * f);
		y = javaFtoi(static_cast<float>(y) * f);
		return *this;
	}

	// Java: public Point offset( int dx, int dy )
	Point& offset(int dx, int dy) {
		x = wrapAdd(x, dx);
		y = wrapAdd(y, dy);
		return *this;
	}

	// Java: public Point offset( Point d )
	Point& offset(const Point& d) {
		x = wrapAdd(x, d.x);
		y = wrapAdd(y, d.y);
		return *this;
	}

	// Java: public boolean isZero()
	bool isZero() const { return x == 0 && y == 0; }

	// Java: public float length()
	//
	// NOTE the Java expression is `(float)Math.sqrt( x * x + y * y )`, so the
	// product/sum happen in *int* and can overflow; the sqrt is then on the
	// (possibly negative) int result. Reproduced literally, including the int
	// overflow, because Java's Math.sqrt(NaN) and sqrt(-n) both give NaN and a
	// caller could therefore observe it.
	float length() const {
		const int32_t xx = wrapMul(x, x);
		const int32_t yy = wrapMul(y, y);
		const int32_t s = wrapAdd(xx, yy);
		return static_cast<float>(std::sqrt(static_cast<double>(s)));
	}

	// Java: public static float distance( Point a, Point b )
	//   float dx = a.x - b.x;
	//
	// The subtraction is *int* arithmetic in Java (int - int), wrapping, and only
	// then widened to float. Doing it in float would differ both in the overflow
	// case and in rounding for coordinates above 2^24, so the int subtraction is
	// done first, exactly as written.
	static float distance(const Point& a, const Point& b) {
		const float dx = static_cast<float>(wrapSub(a.x, b.x));
		const float dy = static_cast<float>(wrapSub(a.y, b.y));
		return static_cast<float>(std::sqrt(static_cast<double>(dx * dx + dy * dy)));
	}

	// Java: @Override public boolean equals( Object obj )
	// `instanceof Point` becomes a same-type comparison; there is no RTTI.
	bool equals(const Point& p) const { return p.x == x && p.y == y; }

	// --- Java integer arithmetic helpers -----------------------------------
	// Java int arithmetic wraps (two's complement), C++ signed overflow is UB.
	// These are file-local in spirit, so they live here as static members of a
	// tiny helper struct rather than polluting the namespace.
private:
	static int32_t wrapAdd(int32_t a, int32_t b) {
		return static_cast<int32_t>(static_cast<uint32_t>(a) + static_cast<uint32_t>(b));
	}
	static int32_t wrapSub(int32_t a, int32_t b) {
		return static_cast<int32_t>(static_cast<uint32_t>(a) - static_cast<uint32_t>(b));
	}
	static int32_t wrapMul(int32_t a, int32_t b) {
		return static_cast<int32_t>(static_cast<uint32_t>(a) * static_cast<uint32_t>(b));
	}
	// Java's narrowing float -> int: NaN -> 0, saturates, else truncates toward
	// zero. (The same helper Random.cpp uses; duplicated to keep this header
	// dependency-free.)
	static int32_t javaFtoi(float f) {
		if (f != f) return 0;
		if (f >= 2147483647.0f) return INT32_MAX;
		if (f <= -2147483648.0f) return INT32_MIN;
		return static_cast<int32_t>(f);
	}
};

}  // namespace utils
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
