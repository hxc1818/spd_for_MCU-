// SPD C++17 port -- com.watabou.utils.RectF (SPN v4.0.3)
//
// Faithful port of
//   shattered-pixel-dungeon/SPD-classes/src/main/java/com/watabou/utils/RectF.java
//
// RectF is the *float* rectangle and Rect is the integer one. They are not
// merged: RectF is used by rendering and by the float-side layout maths, Rect by
// the level grid. Every field and every intermediate stays `float`; nothing here
// may promote to double (Java would not either, since all the fields are float).
#pragma once

#include "game/com/watabou/utils/Point.h"
#include "game/com/watabou/utils/Rect.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace utils {

class RectF {
public:
	// Java: public float left, top, right, bottom;
	float left = 0.0f;
	float top = 0.0f;
	float right = 0.0f;
	float bottom = 0.0f;

	// Java: public RectF() { this( 0, 0, 0, 0 ); }
	RectF() = default;

	// Java: public RectF( RectF rect )
	RectF(const RectF& rect) = default;

	// Java: public RectF( Rect rect ) -- int fields widen to float.
	explicit RectF(const Rect& rect)
		: left(static_cast<float>(rect.left)),
		  top(static_cast<float>(rect.top)),
		  right(static_cast<float>(rect.right)),
		  bottom(static_cast<float>(rect.bottom)) {}

	// Java: public RectF( float left, float top, float right, float bottom )
	RectF(float left, float top, float right, float bottom)
		: left(left), top(top), right(right), bottom(bottom) {}

	// Java: public float width() { return right - left; }
	float width() const { return right - left; }

	// Java: public float height() { return bottom - top; }
	float height() const { return bottom - top; }

	// Java: public float square() { return width() * height(); }
	float square() const { return width() * height(); }

	// Java: public RectF set( float left, float top, float right, float bottom )
	RectF& set(float left, float top, float right, float bottom) {
		this->left = left;
		this->top = top;
		this->right = right;
		this->bottom = bottom;
		return *this;
	}

	// Java: public RectF set( Rect rect ) { return set( rect.left, ... ); }
	// Note this takes the *integer* Rect; the four fields widen to float.
	RectF& set(const Rect& rect) {
		return set(static_cast<float>(rect.left), static_cast<float>(rect.top),
		           static_cast<float>(rect.right), static_cast<float>(rect.bottom));
	}

	// Java: public RectF setPos( float x, float y )
	RectF& setPos(float x, float y) {
		return set(x, y, x + (right - left), y + (bottom - top));
	}

	// Java: public RectF shift( float x, float y )
	RectF& shift(float x, float y) {
		return set(left + x, top + y, right + x, bottom + y);
	}

	// Java: public RectF resize( float w, float h ) { return set( left, top, left+w, top+h ); }
	RectF& resize(float w, float h) { return set(left, top, left + w, top + h); }

	// Java: public boolean isEmpty() { return right <= left || bottom <= top; }
	bool isEmpty() const { return right <= left || bottom <= top; }

	// Java: public RectF setEmpty() { left = right = top = bottom = 0; }
	RectF& setEmpty() {
		left = right = top = bottom = 0;
		return *this;
	}

	// Java: public RectF intersect( RectF other ) -- returns a NEW RectF.
	// Java's Math.max(float,float) is *not* IEEE fmax: it propagates NaN, and it
	// treats -0.0f as less than +0.0f (because it uses `>`), so the literal
	// comparison is written out via javaMax/javaMin.
	RectF intersect(const RectF& other) const {
		RectF result;
		result.left = javaMax(left, other.left);
		result.right = javaMin(right, other.right);
		result.top = javaMax(top, other.top);
		result.bottom = javaMin(bottom, other.bottom);
		return result;
	}

	// Java: public RectF union( RectF other ) -- returns a NEW RectF.
	// `union` is a C++ keyword, so both Java `union` overloads are `unionWith`
	// here (see the same note in Rect.h).
	RectF unionWith(const RectF& other) const {
		RectF result;
		result.left = javaMin(left, other.left);
		result.right = javaMax(right, other.right);
		result.top = javaMin(top, other.top);
		result.bottom = javaMax(bottom, other.bottom);
		return result;
	}

	// Java: public RectF union( float x, float y )  -- MUTATES this.
	RectF& unionWith(float x, float y) {
		if (isEmpty()) {
			return set(x, y, x + 1, y + 1);
		}
		if (x < left) {
			left = x;
		} else if (x >= right) {
			right = x + 1;
		}
		if (y < top) {
			top = y;
		} else if (y >= bottom) {
			bottom = y + 1;
		}
		return *this;
	}

	// Java: public RectF union( Point p ) { return union( p.x, p.y ); }
	// The Point's int fields widen to float at the call, as Java does.
	RectF& unionWith(const Point& p) {
		return unionWith(static_cast<float>(p.x), static_cast<float>(p.y));
	}

	// Java: public boolean inside( Point p )
	//   p.x >= left && p.x < right && p.y >= top && p.y < bottom
	// The int <-> float comparisons are Java's numeric promotion: p.x is widened
	// to float, so this compares float to float, exactly as written.
	bool inside(const Point& p) const {
		const float px = static_cast<float>(p.x);
		const float py = static_cast<float>(p.y);
		return px >= left && px < right && py >= top && py < bottom;
	}

	// Java: public RectF shrink( float d )
	RectF shrink(float d) const {
		return RectF(left + d, top + d, right - d, bottom - d);
	}

	// Java: public RectF shrink() { return shrink( 1 ); }
	// `1` is an int literal widened to float at the call -- Java does this
	// implicitly, so write 1.0f to keep the float-ness visible.
	RectF shrink() const { return shrink(1.0f); }

	// Java: public RectF scale( float d )
	RectF scale(float d) const {
		return RectF(left * d, top * d, right * d, bottom * d);
	}

private:
	// Java Math.max/min for float: NaN propagates, -0.0f < +0.0f.
	static float javaMax(float a, float b) {
		if (a != a) return a;  // NaN wins, as Math.max returns NaN
		if (b != b) return b;
		return (a >= b) ? a : b;
	}
	static float javaMin(float a, float b) {
		if (a != a) return a;
		if (b != b) return b;
		return (a <= b) ? a : b;
	}
};

}  // namespace utils
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
