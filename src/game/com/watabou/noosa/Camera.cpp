// SPD C++17 port -- com.watabou.noosa.Camera. See Camera.h.
#include "game/com/watabou/noosa/Camera.h"

#include <algorithm>
#include <cmath>

#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Visual.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {

namespace {

// Java's narrowing primitive conversion float -> int: truncates toward
// zero, saturates, NaN -> 0. Used by cameraToScreen exactly like `(int)`.
int javaFtoi(float f) {
	if (f != f) return 0;
	if (f >= 2147483647.0f) return 2147483647;
	if (f <= -2147483648.0f) return -2147483648;
	return static_cast<int>(f);
}

}  // namespace

Camera::Camera(int x, int y, int width, int height, float zoom)
    : zoom(zoom) {
	this->x = x;
	this->y = y;
	this->width = width;
	this->height = height;

	screenWidth = static_cast<int>(static_cast<float>(width) * zoom);
	screenHeight = static_cast<int>(static_cast<float>(height) * zoom);

	// Java: matrix = new float[16]; Matrix.setIdentity(matrix);
	matrix[0] = 1;
	matrix[5] = 1;
	matrix[10] = 1;
	matrix[15] = 1;
}

std::vector<spd::Ref<Camera>>& Camera::all() {
	static std::vector<spd::Ref<Camera>> list;
	return list;
}

spd::Ref<Camera> Camera::reset() {
	return reset(createFullscreen(1));
}

spd::Ref<Camera> Camera::reset(const spd::Ref<Camera>& newCamera) {
	invW2 = 2.0f / static_cast<float>(Game::width);
	invH2 = 2.0f / static_cast<float>(Game::height);

	std::vector<spd::Ref<Camera>>& list = all();
	const int length = static_cast<int>(list.size());
	for (int i = 0; i < length; i++) {
		if (list[static_cast<size_t>(i)]) list[static_cast<size_t>(i)]->destroy();
	}
	list.clear();

	main = add(newCamera);
	return main;
}

spd::Ref<Camera> Camera::add(const spd::Ref<Camera>& camera) {
	all().push_back(camera);
	return camera;
}

spd::Ref<Camera> Camera::remove(const spd::Ref<Camera>& camera) {
	std::vector<spd::Ref<Camera>>& list = all();
	list.erase(std::remove(list.begin(), list.end(), camera), list.end());
	return camera;
}

void Camera::updateAll() {
	std::vector<spd::Ref<Camera>>& list = all();
	const int length = static_cast<int>(list.size());
	for (int i = 0; i < length; i++) {
		spd::Ref<Camera>& c = list[static_cast<size_t>(i)];
		if (c && c->exists && c->active) {
			c->update();
		}
	}
}

spd::Ref<Camera> Camera::createFullscreen(float zoom) {
	const int w = static_cast<int>(std::ceil(static_cast<float>(Game::width) / zoom));
	const int h = static_cast<int>(std::ceil(static_cast<float>(Game::height) / zoom));
	auto c = spd::makeRef<Camera>(
	    javaFtoi((static_cast<float>(Game::width) - static_cast<float>(w) * zoom) / 2.0f),
	    javaFtoi((static_cast<float>(Game::height) - static_cast<float>(h) * zoom) / 2.0f),
	    w, h, zoom);
	c->fullScreen = true;
	return c;
}

void Camera::destroy() {
	panIntensity_ = 0.0f;
	Gizmo::destroy();
}

void Camera::zoomTo(float value) {
	zoomTo(value, scroll.x + static_cast<float>(width) / 2.0f,
	        scroll.y + static_cast<float>(height) / 2.0f);
}

void Camera::zoomTo(float value, float fx, float fy) {
	utils::PointF offsetAdjust = centerOffset;
	centerOffset.scale(zoom);
	centerOffset.invScale(value);

	zoom = value;
	width = static_cast<int>(static_cast<float>(screenWidth) / zoom);
	height = static_cast<int>(static_cast<float>(screenHeight) / zoom);

	snapTo(fx - offsetAdjust.x, fy - offsetAdjust.y);
}

void Camera::resize(int w, int h) {
	width = w;
	height = h;
	screenWidth = static_cast<int>(static_cast<float>(w) * zoom);
	screenHeight = static_cast<int>(static_cast<float>(h) * zoom);
}

void Camera::update() {
	Gizmo::update();

	float deadX = 0;
	float deadY = 0;
	if (followTarget_ && followTarget_->visible) {
		// Assign directly to avoid an allocation from sprite.center().
		panTarget_.x = followTarget_->x + followTarget_->widthScaled() / 2.0f;
		panTarget_.y = followTarget_->y + followTarget_->heightScaled() / 2.0f;
		panTarget_.offset(centerOffset);
		deadX = static_cast<float>(width) * followDeadzone_ / 2.0f;
		deadY = static_cast<float>(height) * followDeadzone_ / 2.0f;
	}

	if (panIntensity_ > 0.0f) {
		float panX = panTarget_.x - (scroll.x + static_cast<float>(width) / 2.0f);
		float panY = panTarget_.y - (scroll.y + static_cast<float>(height) / 2.0f);

		if (panX > deadX) {
			panX -= deadX;
		} else if (panX < -deadX) {
			panX += deadX;
		} else {
			panX = 0;
		}

		if (panY > deadY) {
			panY -= deadY;
		} else if (panY < -deadY) {
			panY += deadY;
		} else {
			panY = 0;
		}

		panX *= std::min(1.0f, Game::elapsed * panIntensity_);
		panY *= std::min(1.0f, Game::elapsed * panIntensity_);

		scroll.offset(panX, panY);
	}

	if ((shakeTime_ -= Game::elapsed) > 0) {
		const float damping = shakeTime_ / shakeDuration_;
		shakeX_ = utils::Random::Float(-shakeMagX_, +shakeMagX_) * damping;
		shakeY_ = utils::Random::Float(-shakeMagY_, +shakeMagY_) * damping;
	} else {
		shakeX_ = 0;
		shakeY_ = 0;
	}

	updateMatrix();
}

utils::PointF Camera::center() const {
	return utils::PointF(static_cast<float>(width) / 2.0f,
	                     static_cast<float>(height) / 2.0f);
}

bool Camera::hitTest(float px, float py) const {
	return px >= static_cast<float>(x) && py >= static_cast<float>(y) &&
	       px < static_cast<float>(x + screenWidth) &&
	       py < static_cast<float>(y + screenHeight);
}

void Camera::shift(const utils::PointF& point) {
	scroll.offset(point);
	panIntensity_ = 0.0f;
}

void Camera::setCenterOffset(float cx, float cy) {
	scroll.x += cx - centerOffset.x;
	scroll.y += cy - centerOffset.y;
	panTarget_.x += cx - centerOffset.x;
	panTarget_.y += cy - centerOffset.y;
	centerOffset.set(cx, cy);
}

void Camera::snapTo(float sx, float sy) {
	scroll.set(sx - static_cast<float>(width) / 2.0f,
	           sy - static_cast<float>(height) / 2.0f).offset(centerOffset);
	panIntensity_ = 0.0f;
	followTarget_ = nullptr;
}

void Camera::snapTo(const utils::PointF& point) {
	snapTo(point.x, point.y);
}

void Camera::panTo(const utils::PointF& dst, float intensity) {
	panTarget_.set(dst);
	panTarget_.offset(centerOffset);
	panIntensity_ = intensity;
	followTarget_ = nullptr;
}

void Camera::panFollow(const spd::Ref<Visual>& target, float intensity) {
	followTarget_ = target;
	panIntensity_ = intensity;
}

Visual* Camera::followTarget() const {
	return followTarget_.get();
}

void Camera::setFollowDeadzone(float deadzone) {
	followDeadzone_ = deadzone;
}

utils::PointF Camera::screenToCamera(int px, int py) const {
	return utils::PointF(
	    (static_cast<float>(px) - static_cast<float>(x)) / zoom + scroll.x,
	    (static_cast<float>(py) - static_cast<float>(y)) / zoom + scroll.y);
}

utils::Point Camera::cameraToScreen(float wx, float wy) const {
	return utils::Point(
	    javaFtoi((wx - scroll.x) * zoom + static_cast<float>(x)),
	    javaFtoi((wy - scroll.y) * zoom + static_cast<float>(y)));
}

float Camera::screenWidthF() const {
	return static_cast<float>(width) * zoom;
}

float Camera::screenHeightF() const {
	return static_cast<float>(height) * zoom;
}

utils::PointF Camera::worldToScreen(float wx, float wy) const {
	return utils::PointF(
	    (wx - (scroll.x + shakeX_)) * zoom + static_cast<float>(x),
	    (wy - (scroll.y + shakeY_)) * zoom + static_cast<float>(y));
}

Transform2D Camera::renderTransform() const {
	Transform2D t;
	t.a = zoom;
	t.b = 0;
	t.c = 0;
	t.d = zoom;
	t.e = static_cast<float>(x) - (scroll.x + shakeX_) * zoom;
	t.f = static_cast<float>(y) - (scroll.y + shakeY_) * zoom;
	return t;
}

void Camera::updateMatrix() {
	// Java keeps the commented-out GL chain and writes the final matrix
	// directly; reproduced so invW2/invH2 stay load-bearing.
	matrix[0] = +zoom * invW2;
	matrix[5] = -zoom * invH2;

	matrix[12] = -1.0f + static_cast<float>(x) * invW2 -
	             (scroll.x + shakeX_) * matrix[0];
	matrix[13] = +1.0f - static_cast<float>(y) * invH2 -
	             (scroll.y + shakeY_) * matrix[5];
}

void Camera::shake(float magnitude, float duration) {
	shakeMagX_ = shakeMagY_ = magnitude;
	shakeTime_ = shakeDuration_ = duration;
}

}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
