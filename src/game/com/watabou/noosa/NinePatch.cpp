// SPD C++17 port -- com.watabou.noosa.NinePatch. See NinePatch.h.
#include "game/com/watabou/noosa/NinePatch.h"

#include <utility>

#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Renderer.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {

NinePatch::NinePatch(spd::Ref<Texture> tx, int margin)
    : NinePatch(std::move(tx), margin, margin, margin, margin) {}

NinePatch::NinePatch(spd::Ref<Texture> tx, int mLeft, int mTop, int mRight, int mBottom)
    : NinePatch(std::move(tx), 0, 0, 0, 0, mLeft, mTop, mRight, mBottom) {}

NinePatch::NinePatch(spd::Ref<Texture> tx, int rx, int ry, int rw, int rh, int margin)
    : NinePatch(std::move(tx), rx, ry, rw, rh, margin, margin, margin, margin) {}

NinePatch::NinePatch(spd::Ref<Texture> tx, int rx, int ry, int rw, int rh,
                     int mLeft, int mTop, int mRight, int mBottom)
    : Visual(0, 0, 0, 0), texture_(std::move(tx)) {
	// Java: w = w == 0 ? texture.width : w; (same for h).
	if (rw == 0) rw = texture_ ? texture_->width() : 0;
	if (rh == 0) rh = texture_ ? texture_->height() : 0;

	width = static_cast<float>(rw);
	height = static_cast<float>(rh);

	marginLeft_ = mLeft;
	marginRight_ = mRight;
	marginTop_ = mTop;
	marginBottom_ = mBottom;

	if (texture_) {
		float u0 = 0, v0 = 0, u1 = 0, v1 = 0;
		texture_->uvRect(rx, ry, rx + rw, ry + rh, u0, v0, u1, v1);
		outterF_.set(u0, v0, u1, v1);
		texture_->uvRect(rx + mLeft, ry + mTop, rx + rw - mRight, ry + rh - mBottom,
		                 u0, v0, u1, v1);
		innerF_.set(u0, v0, u1, v1);
	}

	updateSlices();
}

float NinePatch::innerWidth() const {
	return width - static_cast<float>(marginLeft_) - static_cast<float>(marginRight_);
}

float NinePatch::innerHeight() const {
	return height - static_cast<float>(marginTop_) - static_cast<float>(marginBottom_);
}

float NinePatch::innerRight() const {
	return width - static_cast<float>(marginRight_);
}

float NinePatch::innerBottom() const {
	return height - static_cast<float>(marginBottom_);
}

void NinePatch::flipHorizontal(bool value) {
	if (flipHorizontal_ != value) {
		flipHorizontal_ = value;
		updateSlices();
	}
}

void NinePatch::flipVertical(bool value) {
	if (flipVertical_ != value) {
		flipVertical_ = value;
		updateSlices();
	}
}

void NinePatch::size(float w, float h) {
	width = w;
	height = h;
	updateSlices();
}

void NinePatch::updateSlices() {
	// Java: float right = width - marginRight; float bottom = height - marginBottom;
	const float rightEdge = width - static_cast<float>(marginRight_);
	const float bottomEdge = height - static_cast<float>(marginBottom_);

	const float destLeft[3] = {0.0f, static_cast<float>(marginLeft_), rightEdge};
	const float destRight[3] = {static_cast<float>(marginLeft_), rightEdge, width};
	const float destTop[3] = {0.0f, static_cast<float>(marginTop_), bottomEdge};
	const float destBottom[3] = {static_cast<float>(marginTop_), bottomEdge, height};

	// Ascending source rects, outer/inner order as in Java's outterF/innerF.
	// A flip swaps which rect a slice samples (index 2 - i) and the draw call
	// reverses the sampling within it, reproducing Java's descending UVs.
	const float srcLeft[3] = {outterF_.left, innerF_.left, innerF_.right};
	const float srcRight[3] = {innerF_.left, innerF_.right, outterF_.right};
	const float srcTop[3] = {outterF_.top, innerF_.top, innerF_.bottom};
	const float srcBottom[3] = {innerF_.top, innerF_.bottom, outterF_.bottom};

	for (int row = 0; row < 3; row++) {
		const int sourceRow = flipVertical_ ? (2 - row) : row;
		for (int col = 0; col < 3; col++) {
			const int sourceCol = flipHorizontal_ ? (2 - col) : col;
			Slice& s = slices_[row * 3 + col];
			s.dx = destLeft[col];
			s.dy = destTop[row];
			s.dw = destRight[col] - destLeft[col];
			s.dh = destBottom[row] - destTop[row];
			s.u0 = srcLeft[sourceCol];
			s.u1 = srcRight[sourceCol];
			s.v0 = srcTop[sourceRow];
			s.v1 = srcBottom[sourceRow];
		}
	}
}

void NinePatch::draw() {
	if (!texture_) return;

	Visual::draw();

	Camera* cam = camera();
	if (cam == nullptr) return;

	Renderer* renderer = Game::renderer();
	if (renderer == nullptr) return;

	const Lighting light = lighting();

	for (int i = 0; i < 9; i++) {
		const Slice& s = slices_[i];
		if (s.dw <= 0.0f || s.dh <= 0.0f) continue;

		// The rasteriser draws a quad anchored at the model origin, so shift
		// the model into this slice's corner of the patch.
		Transform2D model = matrix_;
		model.translate(s.dx, s.dy);

		renderer->drawTexture(*texture_, utils::RectF(s.u0, s.v0, s.u1, s.v1),
		                      s.dw, s.dh, model, *cam,
		                      flipHorizontal_, flipVertical_, light);
	}
}

void NinePatch::destroy() {
	Visual::destroy();
}

}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
