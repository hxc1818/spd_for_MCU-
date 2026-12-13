// SPD C++17 port -- com.watabou.utils.Rect (SPN v4.0.3)
//
// Faithful port of
//   shattered-pixel-dungeon/SPD-classes/src/main/java/com/watabou/utils/Rect.java
//
// Rect is the *integer* rectangle (RectF is the float one; do not merge them).
// All arithmetic is int and all comparisons are copied from the Java source
// literally, including the inclusive/exclusive edges: `inside` is
// [left,right) x [top,bottom) while `getPoints` iterates *inclusive* of
// right/bottom. Those two disagree in the original and that disagreement is
// load-bearing for level generation, so it is preserved.
#pragma once

#include "compat/compat.h"
#include "compat/java_list.h"
#include "game/com/watabou/utils/Random.h"
#include "game/com/watabou/utils/Point.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace utils {

class Rect {
public:
	// Java: public int left, top, right, bottom;
	int left = 0;
	int top = 0;
	int right = 0;
	int bottom = 0;

	// Java: public Rect() { this( 0, 0, 0, 0 ); }
	Rect() = default;

	// Java: public Rect( Rect rect )
	Rect(const Rect& rect) = default;

	// Java: public Rect( int left, int top, int right, int bottom )
	Rect(int left, int top, int right, int bottom)
		: left(left), top(top), right(right), bottom(bottom) {}

	// Java: public int width() { return right - left; }
	int width() const { return wrapSub(right, left); }

	// Java: public int height() { return bottom - top; }
	int height() const { return wrapSub(bottom, top); }

	// Java: public int square() { return width() * height(); }
	int square() const { return wrapMul(width(), height()); }

	// Java: public Rect set( int left, int top, int right, int bottom )
	Rect& set(int left, int top, int right, int bottom) {
		this->left = left;
		this->top = top;
		this->right = right;
		this->bottom = bottom;
		return *this;
	}

	// Java: public Rect set( Rect rect )
	Rect& set(const Rect& rect) {
		return set(rect.left, rect.top, rect.right, rect.bottom);
	}

	// Java: public Rect setPos( int x, int y )
	//   return set( x, y, x + (right - left), y + (bottom - top) );
	Rect& setPos(int x, int y) {
		return set(x, y, wrapAdd(x, wrapSub(right, left)), wrapAdd(y, wrapSub(bottom, top)));
	}

	// Java: public Rect shift( int x, int y )
	Rect& shift(int x, int y) {
		return set(wrapAdd(left, x), wrapAdd(top, y), wrapAdd(right, x), wrapAdd(bottom, y));
	}

	// Java: public Rect resize( int w, int h ) { return set( left, top, left+w, top+h ); }
	Rect& resize(int w, int h) {
		return set(left, top, wrapAdd(left, w), wrapAdd(top, h));
	}

	// Java: public boolean isEmpty() { return right <= left || bottom <= top; }
	bool isEmpty() const { return right <= left || bottom <= top; }

	// Java: public Rect setEmpty() { left = right = top = bottom = 0; }
	Rect& setEmpty() {
		left = right = top = bottom = 0;
		return *this;
	}

	// Java: public Rect intersect( Rect other )
	// Returns a NEW Rect; does not mutate. Math.max/min on int.
	Rect intersect(const Rect& other) const {
		Rect result;
		result.left = left > other.left ? left : other.left;
		result.right = right < other.right ? right : other.right;
		result.top = top > other.top ? top : other.top;
		result.bottom = bottom < other.bottom ? bottom : other.bottom;
		return result;
	}

	// Java: public Rect union( Rect other )
	//
	// NAME DEVIATION, unavoidable: `union` is a C++ keyword, so the Java name
	// cannot be used. Both `union` overloads (the non-mutating one taking a Rect
	// and the mutating one taking x,y) become `unionWith`, which keeps the
	// position, arity and meaning recognisable in a diff. Same reason BArray's
	// `and`/`or`/`not` are `and_`/`or_`/`not_`.
	Rect unionWith(const Rect& other) const {
		Rect result;
		result.left = left < other.left ? left : other.left;
		result.right = right > other.right ? right : other.right;
		result.top = top < other.top ? top : other.top;
		result.bottom = bottom > other.bottom ? bottom : other.bottom;
		return result;
	}

	// Java: public Rect union( int x, int y )  -- MUTATES this.
	//
	// Note the `>=`/`<=`-style edges: an x already equal to right extends it,
	// an x strictly inside [left,right) does not. Copied literally.
	Rect& unionWith(int x, int y) {
		if (isEmpty()) {
			return set(x, y, wrapAdd(x, 1), wrapAdd(y, 1));
		}
		if (x < left) {
			left = x;
		} else if (x >= right) {
			right = wrapAdd(x, 1);
		}
		if (y < top) {
			top = y;
		} else if (y >= bottom) {
			bottom = wrapAdd(y, 1);
		}
		return *this;
	}

	// Java: public Rect union( Point p ) { return union( p.x, p.y ); }
	Rect& unionWith(const Point& p) { return unionWith(p.x, p.y); }

	// Java: public boolean inside( Point p )
	//   p.x >= left && p.x < right && p.y >= top && p.y < bottom
	bool inside(const Point& p) const {
		return p.x >= left && p.x < right && p.y >= top && p.y < bottom;
	}

	// Java: public Point center()
	//   new Point( (left + right) / 2 + (((right - left) % 2) == 0 ? Random.Int(2) : 0),
	//              (top + bottom) / 2 + (((bottom - top) % 2) == 0 ? Random.Int(2) : 0) )
	//
	// Two hazards, both preserved:
	//   * `(left+right)/2` is Java int division: truncates toward zero, so for
	//     negative coordinates it rounds *up* (toward 0), not down.
	//   * `% 2` on a negative difference is -1, which is != 0, so the random
	//     offset is NOT applied for odd negative sizes. Copying `== 0` literally
	//     is the whole point here.
	// The generator is consumed in Java's argument order: x first, then y.
	// Named fully: the already-ported Random lives in spd::game::watabou
	// (mirroring the Java package com.watabou.utils at its original port
	// location), not in this package.
	Point center() const {
		const bool evenW = javaRem(wrapSub(right, left), 2) == 0;
		const bool evenH = javaRem(wrapSub(bottom, top), 2) == 0;
		int cx = javaDiv(wrapAdd(left, right), 2);
		if (evenW) cx = wrapAdd(cx, ::spd::game::com::watabou::utils::Random::Int(2));
		int cy = javaDiv(wrapAdd(top, bottom), 2);
		if (evenH) cy = wrapAdd(cy, ::spd::game::com::watabou::utils::Random::Int(2));
		return Point(cx, cy);
	}

	// Java: public Rect shrink( int d )
	Rect shrink(int d) const {
		return Rect(wrapAdd(left, d), wrapAdd(top, d), wrapSub(right, d), wrapSub(bottom, d));
	}

	// Java: public Rect shrink() { return shrink( 1 ); }
	Rect shrink() const { return shrink(1); }

	// Java: public Rect scale( int d )
	Rect scale(int d) const {
		return Rect(wrapMul(left, d), wrapMul(top, d), wrapMul(right, d), wrapMul(bottom, d));
	}

	// Java: public ArrayList<Point> getPoints()
	//   for (int i = left; i <= right; i++)
	//     for (int j = top; j <= bottom; j++) points.add(new Point(i, j));
	// Inclusive of right/bottom -- deliberately NOT the same edges as `inside`.
	// Integer iteration to avoid the classic `i <= right` size_t wrap when
	// right == INT_MAX; an empty or inverted rect yields nothing, like Java.
	// Counts are kept in int64 so a huge rect cannot loop forever, and the
	// inner loops break on reaching the *inclusive* bound rather than testing
	// `i <= right` (which would overflow at INT_MAX).
	spd::ArrayList<Point> getPoints() const {
		spd::ArrayList<Point> points;
		// Java's `i <= right` / `j <= bottom` also yield nothing when the rect is
		// inverted, so the outer/inner guards keep that: an inverted rect must not
		// fall into the `;; j++` form below and run forever.
		if (right < left || bottom < top) {
			return points;
		}
		for (int i = left;; i++) {
			for (int j = top;; j++) {
				points.add(Point(i, j));
				if (j == bottom) break;
			}
			if (i == right) break;
		}
		return points;
	}

private:
	// Java int arithmetic: wraps, where C++ signed overflow is UB.
	static int wrapAdd(int a, int b) {
		return static_cast<int>(static_cast<unsigned>(a) + static_cast<unsigned>(b));
	}
	static int wrapSub(int a, int b) {
		return static_cast<int>(static_cast<unsigned>(a) - static_cast<unsigned>(b));
	}
	static int wrapMul(int a, int b) {
		return static_cast<int>(static_cast<unsigned>(a) * static_cast<unsigned>(b));
	}
	// Java `/` and `%` on int: truncate toward zero, division by zero throws
	// ArithmeticException (it cannot be caught here, so assert instead).
	// `%` in Java has the sign of the *dividend*, same as C++11.
	static int javaDiv(int a, int b) {
		if (b == 0) {
			SPD_ASSERT(false, "Rect.center(): Java int division by zero");
			return 0;
		}
		if (b == -1) return static_cast<int>(0u - static_cast<unsigned>(a));  // INT_MIN/-1
		return a / b;
	}
	static int javaRem(int a, int b) {
		if (b == 0) {
			SPD_ASSERT(false, "Rect.center(): Java int remainder by zero");
			return 0;
		}
		if (b == -1) return 0;
		return a % b;
	}
};

}  // namespace utils
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
