// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.painters.
// Painter (SPN v4.0.3). See Painter.h for the Room-overload rationale and the
// Java semantics this file preserves.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"

#include <algorithm>
#include <cstdint>
#include <vector>

#include "compat/java_string.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace painters {

using spd::game::com::watabou::utils::Point;
using spd::game::com::watabou::utils::Rect;

namespace {

// Java int arithmetic wraps; C++ signed overflow is UB.
int32_t wrapAdd(int32_t a, int32_t b) {
	return static_cast<int32_t>(static_cast<uint32_t>(a) +
	                            static_cast<uint32_t>(b));
}
int32_t wrapSub(int32_t a, int32_t b) {
	return static_cast<int32_t>(static_cast<uint32_t>(a) -
	                            static_cast<uint32_t>(b));
}
int32_t wrapMul(int32_t a, int32_t b) {
	return static_cast<int32_t>(static_cast<uint32_t>(a) *
	                            static_cast<uint32_t>(b));
}

// Java's int division: /0 throws ArithmeticException; INT_MIN/-1 wraps.
int32_t javaDiv(int32_t a, int32_t b) {
	if (b == 0) {
		spd::throwJavaException("ArithmeticException",
		                        "Painter: int division by zero");
	}
	if (b == -1) return wrapSub(0, a);
	return a / b;
}

// java.util.Arrays.fill(int[] a, int from, int to, int value): the
// IllegalArgumentException check comes FIRST, then the bounds check.
void arrayFill(std::vector<int32_t>& map, int32_t from, int32_t to,
               int32_t value) {
	if (from > to) {
		spd::throwJavaException(
			"IllegalArgumentException",
			"Painter: Arrays.fill fromIndex(%d) > toIndex(%d)", from, to);
	}
	if (from < 0 || to > static_cast<int32_t>(map.size())) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"Painter: Arrays.fill [%d,%d) outside map of %d cells", from, to,
			static_cast<int>(map.size()));
	}
	std::fill(map.begin() + from, map.begin() + to, value);
}

// Java Math.round(float): floor(x + 0.5f), NaN -> 0, saturating.
int32_t javaRoundF(float a) {
	return spd::Math::toInt(std::floor(static_cast<double>(a) + 0.5));
}

}  // namespace

// Java: public static void set(Level level, int cell, int value) (:42-44)
void Painter::set(Level& level, int cell, int value) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.map.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "Painter::set(%d): map has %d cells", cell,
		                        static_cast<int>(level.map.size()));
	}
	level.map[static_cast<size_t>(cell)] = value;
}

// Java: public static void set(Level level, int x, int y, int value) (:46-48)
void Painter::set(Level& level, int x, int y, int value) {
	set(level, wrapAdd(x, wrapMul(y, level.width())), value);
}

// Java: public static void set(Level level, Point p, int value) (:50-52)
void Painter::set(Level& level, const Point& p, int value) {
	set(level, p.x, p.y, value);
}

// Java: public static void fill(Level level, int x, int y, int w, int h,
//                               int value) (:54-62)
void Painter::fill(Level& level, int x, int y, int w, int h, int value) {
	const int width = level.width();
	int32_t pos = wrapAdd(wrapMul(y, width), x);
	const int32_t endY = wrapAdd(y, h);
	for (int32_t i = y; i < endY; i = wrapAdd(i, 1)) {
		arrayFill(level.map, pos, wrapAdd(pos, w), value);
		pos = wrapAdd(pos, width);
	}
}

// Java: public static void fill(Level level, Rect rect, int value) (:64-66)
void Painter::fill(Level& level, const Rect& rect, int value) {
	fill(level, rect.left, rect.top, rect.width(), rect.height(), value);
}

// Java: public static void fill(Level level, Rect rect, int m, int value)
// (:68-70)
void Painter::fill(Level& level, const Rect& rect, int m, int value) {
	fill(level, wrapAdd(rect.left, m), wrapAdd(rect.top, m),
	     wrapSub(rect.width(), wrapMul(m, 2)),
	     wrapSub(rect.height(), wrapMul(m, 2)), value);
}

// Java: public static void fill(Level level, Rect rect, int l, int t, int r,
//                               int b, int value) (:72-74)
void Painter::fill(Level& level, const Rect& rect, int l, int t, int r, int b,
                   int value) {
	fill(level, wrapAdd(rect.left, l), wrapAdd(rect.top, t),
	     wrapSub(rect.width(), wrapAdd(l, r)),
	     wrapSub(rect.height(), wrapAdd(t, b)), value);
}

// Room overloads: Java's virtual dispatch would use Room.width()/height()
// (inclusive edges) even though the parameter is declared Rect. Same bodies,
// with the Room size. See Painter.h.
void Painter::fill(Level& level, const Room& rect, int value) {
	fill(level, rect.left, rect.top, rect.width(), rect.height(), value);
}

void Painter::fill(Level& level, const Room& rect, int m, int value) {
	fill(level, wrapAdd(rect.left, m), wrapAdd(rect.top, m),
	     wrapSub(rect.width(), wrapMul(m, 2)),
	     wrapSub(rect.height(), wrapMul(m, 2)), value);
}

void Painter::fill(Level& level, const Room& rect, int l, int t, int r, int b,
                   int value) {
	fill(level, wrapAdd(rect.left, l), wrapAdd(rect.top, t),
	     wrapSub(rect.width(), wrapAdd(l, r)),
	     wrapSub(rect.height(), wrapAdd(t, b)), value);
}

// Java: public static void drawLine(Level level, Point from, Point to,
//                                   int value) (:76-98)
void Painter::drawLine(Level& level, const Point& from, const Point& to,
                       int value) {
	float x = static_cast<float>(from.x);
	float y = static_cast<float>(from.y);
	// Java: float dx = to.x - from.x; -- the subtraction is int (wrapping),
	// then widened.
	float dx = static_cast<float>(wrapSub(to.x, from.x));
	float dy = static_cast<float>(wrapSub(to.y, from.y));

	const bool movingbyX = spd::Math::abs(dx) >= spd::Math::abs(dy);
	if (movingbyX) {
		dy /= spd::Math::abs(dx);
		dx /= spd::Math::abs(dx);
	} else {
		dx /= spd::Math::abs(dy);
		dy /= spd::Math::abs(dy);
	}

	set(level, javaRoundF(x), javaRoundF(y), value);
	// Java compares int to float (the int is widened), exactly as here.
	while ((movingbyX && to.x != x) || (!movingbyX && to.y != y)) {
		x += dx;
		y += dy;
		set(level, javaRoundF(x), javaRoundF(y), value);
	}
}

// Java: public static void fillEllipse(Level level, Rect rect, int value)
// (:100-102)
void Painter::fillEllipse(Level& level, const Rect& rect, int value) {
	fillEllipse(level, rect.left, rect.top, rect.width(), rect.height(), value);
}

// Java: public static void fillEllipse(Level level, Rect rect, int m,
//                                      int value) (:104-106)
void Painter::fillEllipse(Level& level, const Rect& rect, int m, int value) {
	fillEllipse(level, wrapAdd(rect.left, m), wrapAdd(rect.top, m),
	            wrapSub(rect.width(), wrapMul(m, 2)),
	            wrapSub(rect.height(), wrapMul(m, 2)), value);
}

// Java: public static void fillEllipse(Level level, int x, int y, int w, int h,
//                                      int value) (:108-139)
void Painter::fillEllipse(Level& level, int x, int y, int w, int h, int value) {
	const double radH = static_cast<double>(static_cast<float>(h) / 2.0f);
	const double radW = static_cast<double>(static_cast<float>(w) / 2.0f);

	for (int i = 0; i < h; i++) {
		const double rowY = -radH + 0.5 + i;
		double rowW = 2.0 * spd::Math::sqrt((radW * radW) *
		                                   (1.0 - (rowY * rowY) / (radH * radH)));

		if (w % 2 == 0) {
			rowW = static_cast<double>(spd::Math::round(rowW / 2.0)) * 2.0;
		} else {
			rowW = spd::Math::floor(rowW / 2.0) * 2.0;
			rowW++;
		}

		const int32_t rowWInt = spd::Math::toInt(rowW);
		const int32_t cell = wrapAdd(
			wrapAdd(x, javaDiv(wrapSub(w, rowWInt), 2)),
			wrapMul(wrapAdd(y, i), level.width()));
		arrayFill(level.map, cell, wrapAdd(cell, rowWInt), value);
	}
}

void Painter::fillEllipse(Level& level, const Room& rect, int value) {
	fillEllipse(level, rect.left, rect.top, rect.width(), rect.height(), value);
}

void Painter::fillEllipse(Level& level, const Room& rect, int m, int value) {
	fillEllipse(level, wrapAdd(rect.left, m), wrapAdd(rect.top, m),
	            wrapSub(rect.width(), wrapMul(m, 2)),
	            wrapSub(rect.height(), wrapMul(m, 2)), value);
}

// Java: public static void fillDiamond(Level level, Rect rect, int value)
// (:141-143)
void Painter::fillDiamond(Level& level, const Rect& rect, int value) {
	fillDiamond(level, rect.left, rect.top, rect.width(), rect.height(), value);
}

// Java: public static void fillDiamond(Level level, Rect rect, int m,
//                                      int value) (:145-147)
void Painter::fillDiamond(Level& level, const Rect& rect, int m, int value) {
	fillDiamond(level, wrapAdd(rect.left, m), wrapAdd(rect.top, m),
	            wrapSub(rect.width(), wrapMul(m, 2)),
	            wrapSub(rect.height(), wrapMul(m, 2)), value);
}

// Java: public static void fillDiamond(Level level, int x, int y, int w, int h,
//                                      int value) (:149-162)
void Painter::fillDiamond(Level& level, int x, int y, int w, int h, int value) {
	int diamondWidth = wrapSub(w, wrapSub(wrapSub(h, 2), h % 2));
	diamondWidth = spd::Math::max(diamondWidth, w % 2 == 0 ? 2 : 3);

	if (h < 0) return;  // Java's `i <= h` never runs for a negative h.
	for (int32_t i = 0;; i = wrapAdd(i, 1)) {
		fill(level, wrapAdd(x, javaDiv(wrapSub(w, diamondWidth), 2)),
		     wrapAdd(y, i), diamondWidth, wrapSub(h, wrapMul(2, i)), value);
		diamondWidth = wrapAdd(diamondWidth, 2);
		if (diamondWidth > w) break;
		if (i == h) break;
	}
}

void Painter::fillDiamond(Level& level, const Room& rect, int value) {
	fillDiamond(level, rect.left, rect.top, rect.width(), rect.height(), value);
}

void Painter::fillDiamond(Level& level, const Room& rect, int m, int value) {
	fillDiamond(level, wrapAdd(rect.left, m), wrapAdd(rect.top, m),
	            wrapSub(rect.width(), wrapMul(m, 2)),
	            wrapSub(rect.height(), wrapMul(m, 2)), value);
}

// Java: public static Point drawInside(Level level, Room room, Point from,
//                                      int n, int value) (:164-186)
Point Painter::drawInside(Level& level, Room& room, const Point& from, int n,
                          int value) {
	Point step;
	if (from.x == room.left) {
		step.set(+1, 0);
	} else if (from.x == room.right) {
		step.set(-1, 0);
	} else if (from.y == room.top) {
		step.set(0, +1);
	} else if (from.y == room.bottom) {
		step.set(0, -1);
	}

	Point p(from);
	p.offset(step);
	for (int i = 0; i < n; i++) {
		if (value != -1) {
			set(level, p, value);
		}
		p.offset(step);
	}
	return p;
}

}  // namespace painters
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
