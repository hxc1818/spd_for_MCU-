// SPD C++17 port -- com.watabou.noosa.Visual. See Visual.h.
#include "game/com/watabou/noosa/Visual.h"

#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/NoosaScript.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {

Visual::Visual(float x, float y, float width, float height)
    : x(x), y(y), width(width), height(height) {
	resetColor();
}

void Visual::update() {
	updateMotion();
}

void Visual::draw() {
	// Java caches the last inputs and rebuilds the matrix only when one of
	// them changed. Same comparison, same fields.
	if (!matrixValid_ ||
	    lastX_ != x || lastY_ != y ||
	    lastW_ != width || lastH_ != height ||
	    lastA_ != angle ||
	    lastScale_.x != scale.x || lastScale_.y != scale.y ||
	    lastOrigin_.x != origin.x || lastOrigin_.y != origin.y) {

		lastX_ = x;
		lastY_ = y;
		lastW_ = width;
		lastH_ = height;
		lastA_ = angle;
		lastScale_.x = scale.x;
		lastScale_.y = scale.y;
		lastOrigin_.x = origin.x;
		lastOrigin_.y = origin.y;
		matrixValid_ = true;

		updateMatrix();
	}
}

void Visual::updateMatrix() {
	// Java: Matrix.setIdentity; translate(x,y); if origin != 0 translate(origin);
	//       if angle != 0 rotate(angle); if scale != 1 scale(scale);
	//       if origin != 0 translate(-origin);
	matrix_ = Transform2D::identity();
	matrix_.translate(x, y);
	if (origin.x != 0 || origin.y != 0) {
		matrix_.translate(origin.x, origin.y);
	}
	if (angle != 0) {
		matrix_.rotate(angle);
	}
	if (scale.x != 1 || scale.y != 1) {
		matrix_.scale(scale.x, scale.y);
	}
	if (origin.x != 0 || origin.y != 0) {
		matrix_.translate(-origin.x, -origin.y);
	}
}

utils::PointF& Visual::point(utils::PointF& p) {
	x = p.x;
	y = p.y;
	return p;
}

utils::Point& Visual::point(utils::Point& p) {
	x = static_cast<float>(p.x);
	y = static_cast<float>(p.y);
	return p;
}

utils::PointF Visual::center() const {
	return utils::PointF(x + widthScaled() / 2, y + heightScaled() / 2);
}

utils::PointF& Visual::center(utils::PointF& p) {
	x = p.x - widthScaled() / 2;
	y = p.y - heightScaled() / 2;
	return p;
}

utils::PointF Visual::center(const Visual& v) const {
	return utils::PointF(
	    x + (widthScaled() - v.widthScaled()) / 2.0f,
	    y + (heightScaled() - v.heightScaled()) / 2.0f);
}

void Visual::originToCenter() {
	origin.set(width / 2, height / 2);
}

void Visual::updateMotion() {
	if (acc.x != 0) {
		speed.x += acc.x * Game::elapsed;
	}
	if (speed.x != 0) {
		x += speed.x * Game::elapsed;
	}

	if (acc.y != 0) {
		speed.y += acc.y * Game::elapsed;
	}
	if (speed.y != 0) {
		y += speed.y * Game::elapsed;
	}

	if (angularSpeed != 0) {
		angle += angularSpeed * Game::elapsed;
	}
}

void Visual::alpha(float value) {
	am = value;
	aa = 0;
}

void Visual::invert() {
	rm = gm = bm = -1.0f;
	ra = ga = ba = +1.0f;
}

void Visual::lightness(float value) {
	if (value < 0.5f) {
		rm = gm = bm = value * 2.0f;
		ra = ga = ba = 0;
	} else {
		rm = gm = bm = 2.0f - value * 2.0f;
		ra = ga = ba = value * 2.0f - 1.0f;
	}
}

void Visual::brightness(float value) {
	rm = gm = bm = value;
}

void Visual::tint(float r, float g, float b, float strength) {
	rm = gm = bm = 1.0f - strength;
	ra = r * strength;
	ga = g * strength;
	ba = b * strength;
}

void Visual::tint(int color, float strength) {
	rm = gm = bm = 1.0f - strength;
	ra = static_cast<float>((color >> 16) & 0xFF) / 255.0f * strength;
	ga = static_cast<float>((color >> 8) & 0xFF) / 255.0f * strength;
	ba = static_cast<float>(color & 0xFF) / 255.0f * strength;
}

void Visual::tint(int color) {
	tint(color & 0xFFFFFF, static_cast<float>((color >> 24) & 0xFF) / 255.0f);
}

void Visual::color(float r, float g, float b) {
	rm = gm = bm = 0;
	ra = r;
	ga = g;
	ba = b;
}

void Visual::color(int value) {
	color(static_cast<float>((value >> 16) & 0xFF) / 255.0f,
	      static_cast<float>((value >> 8) & 0xFF) / 255.0f,
	      static_cast<float>(value & 0xFF) / 255.0f);
}

void Visual::hardlight(float r, float g, float b) {
	ra = ga = ba = 0;
	rm = r;
	gm = g;
	bm = b;
}

void Visual::hardlight(int color) {
	// Faithful to the Java bug: the red channel has no & 0xFF mask here,
	// unlike tint(int, float). Keep it; it only differs for values with
	// junk above bit 23.
	hardlight(static_cast<float>(color >> 16) / 255.0f,
	          static_cast<float>((color >> 8) & 0xFF) / 255.0f,
	          static_cast<float>(color & 0xFF) / 255.0f);
}

void Visual::resetColor() {
	rm = gm = bm = am = 1;
	ra = ga = ba = aa = 0;
}

bool Visual::overlapsPoint(float px, float py) const {
	return px >= x && px < x + width * scale.x &&
	       py >= y && py < y + height * scale.y;
}

bool Visual::overlapsScreenPoint(int px, int py) const {
	Camera* c = const_cast<Visual*>(this)->camera();
	if (c == nullptr) return false;
	if (!c->hitTest(static_cast<float>(px), static_cast<float>(py))) return false;

	const utils::PointF p = c->screenToCamera(px, py);
	return overlapsPoint(p.x, p.y);
}

bool Visual::isVisible() {
	Camera* c = camera();

	if (c == nullptr || !visible) return false;

	// Java FIXME: the calculations below ignore angle, so assume visible if
	// angle != 0. Preserved.
	if (angle != 0) return true;

	// x coord
	if (x > c->scroll.x + static_cast<float>(c->width)) {
		return false;
	} else if (!(x >= c->scroll.x || x + widthScaled() >= c->scroll.x)) {
		return false;
	}

	// y coord
	if (y > c->scroll.y + static_cast<float>(c->height)) {
		return false;
	} else if (!(y >= c->scroll.y || y + heightScaled() >= c->scroll.y)) {
		return false;
	}

	return true;
}

Lighting Visual::lighting() const {
	// Java has no Visual.lighting(); every drawable calls
	// NoosaScript.lighting(rm, gm, bm, am, ra, ga, ba, aa), which scales the
	// three colour multipliers by the global brightnessMulti before pushing
	// the uniforms (NoosaScript.java:156-163). Applying it here makes both
	// the quad and the triangle path see exactly the Java uniform values:
	// the additive terms and the alphas are not scaled.
	Lighting l;
	l.rm = rm * NoosaScript::brightnessMulti;
	l.gm = gm * NoosaScript::brightnessMulti;
	l.bm = bm * NoosaScript::brightnessMulti;
	l.am = am;
	l.ra = ra; l.ga = ga; l.ba = ba; l.aa = aa;
	return l;
}

}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
