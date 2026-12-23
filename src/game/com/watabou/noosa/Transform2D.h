// SPD C++17 port -- 2D affine transform used by the software renderer.
//
// noosa is written against OpenGL and keeps a 4x4 matrix per Visual
// (Visual.matrix) which the shader multiplies with the camera matrix. The PC
// port draws into an RGB565 framebuffer through the HAL (src/hal/hal.h), so
// only the 2D part of that matrix is observable: translation, rotation and
// scaling. This is that 2D part, stored like the classic 3x2 affine matrix
//
//     | a  c  e |        x' = a*x + c*y + e
//     | b  d  f |        y' = b*x + d*y + f
//     | 0  0  1 |
//
// The operation ORDER mirrors com.watabou.glwrap.Matrix: every helper
// post-multiplies (M = M * T), exactly like Matrix.translate/rotate/scale do,
// because Visual.updateMatrix relies on that order:
//
//     identity; translate(x,y); translate(origin); rotate(angle);
//     scale(scale); translate(-origin);
//
// Everything stays float, like the Java code. No fast-math: the build forbids
// it and these values feed hit testing and rendering positions.
#pragma once

#include <cmath>

#include "game/com/watabou/utils/PointF.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {

struct Transform2D {
	float a = 1, b = 0, c = 0, d = 1, e = 0, f = 0;

	static Transform2D identity() { return Transform2D(); }

	// M = M * T(tx, ty)
	void translate(float tx, float ty) {
		e += a * tx + c * ty;
		f += b * tx + d * ty;
	}

	// M = M * R(angle). `angle` is in DEGREES, like noosa's Visual.angle.
	// Java's Matrix multiplies by G2RAD (0.017453292...) then calls
	// Math.sin/cos on the float promoted to double; reproduced literally.
	void rotate(float angleDegrees) {
		constexpr float kG2Rad = 0.01745329251994329576923690768489f;
		const float rad = angleDegrees * kG2Rad;
		const float sn = static_cast<float>(std::sin(static_cast<double>(rad)));
		const float cs = static_cast<float>(std::cos(static_cast<double>(rad)));
		const float na = a * cs + c * sn;
		const float nb = b * cs + d * sn;
		const float nc = -a * sn + c * cs;
		const float nd = -b * sn + d * cs;
		a = na; b = nb; c = nc; d = nd;
	}

	// M = M * skewX(angle). `angle` is in DEGREES (Java Matrix.skewX:
	// e += -a*tan(angle*G2RAD); f += -b*tan(angle*G2RAD)).
	void skewX(float angleDegrees) {
		constexpr float kG2Rad = 0.01745329251994329576923690768489f;
		const double t = std::tan(static_cast<double>(angleDegrees) * kG2Rad);
		e = static_cast<float>(static_cast<double>(e) -
		                       static_cast<double>(a) * t);
		f = static_cast<float>(static_cast<double>(f) -
		                       static_cast<double>(b) * t);
	}

	// M = M * S(sx, sy)
	void scale(float sx, float sy) {
		a *= sx;
		b *= sx;
		c *= sy;
		d *= sy;
	}

	void transformPoint(float x, float y, float& ox, float& oy) const {
		ox = a * x + c * y + e;
		oy = b * x + d * y + f;
	}

	utils::PointF transformPoint(float x, float y) const {
		float ox = 0, oy = 0;
		transformPoint(x, y, ox, oy);
		return utils::PointF(ox, oy);
	}

	// this * other: applies `other` first, then `this` (matrix composition).
	Transform2D multiply(const Transform2D& o) const {
		Transform2D r;
		r.a = a * o.a + c * o.b;
		r.b = b * o.a + d * o.b;
		r.c = a * o.c + c * o.d;
		r.d = b * o.c + d * o.d;
		r.e = a * o.e + c * o.f + e;
		r.f = b * o.e + d * o.f + f;
		return r;
	}

	// Inverse transform, used by the rasteriser to walk destination pixels
	// and ask "which source pixel lands here?". Returns false for a singular
	// matrix (zero scale) instead of dividing by zero.
	bool invert(Transform2D& out) const {
		const float det = a * d - b * c;
		if (det == 0.0f) return false;
		const float inv = 1.0f / det;
		out.a = d * inv;
		out.b = -b * inv;
		out.c = -c * inv;
		out.d = a * inv;
		out.e = (c * f - d * e) * inv;
		out.f = (b * e - a * f) * inv;
		return true;
	}
};

}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
