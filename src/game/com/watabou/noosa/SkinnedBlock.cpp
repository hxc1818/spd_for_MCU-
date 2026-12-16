// SPD C++17 port -- com.watabou.noosa.SkinnedBlock. See SkinnedBlock.h.
#include "game/com/watabou/noosa/SkinnedBlock.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {

SkinnedBlock::SkinnedBlock(float width, float height,
                           const spd::Ref<Texture>& tx)
    : Image(tx) {
	// Java: texture.wrap( REPEAT, REPEAT ); -- no GL wrap mode in the
	// software renderer; documented in the header.
	size(width, height);
}

void SkinnedBlock::frame(const utils::RectF&) {
	// Java: scaleX = scaleY = 1; offsetX = offsetY = 0;
	//         super.frame( new RectF( 0, 0, 1, 1 ) );
	scaleX_ = 1;
	scaleY_ = 1;
	offsetX_ = 0;
	offsetY_ = 0;
	Image::frame(utils::RectF(0, 0, 1, 1));
}

void SkinnedBlock::updateFrame() {
	if (!texture) return;

	if (autoAdjust) {
		while (offsetX_ > texture->width()) {
			offsetX_ -= texture->width();
		}
		while (offsetX_ < -texture->width()) {
			offsetX_ += texture->width();
		}
		while (offsetY_ > texture->height()) {
			offsetY_ -= texture->height();
		}
		while (offsetY_ < -texture->height()) {
			offsetY_ += texture->height();
		}
	}

	const float tw = 1.0f / texture->width();
	const float th = 1.0f / texture->height();

	const float u0 = offsetX_ * tw;
	const float v0 = offsetY_ * th;
	const float u1 = u0 + width * tw / scaleX_;
	const float v1 = v0 + height * th / scaleY_;

	// Java writes these into vertices[2..15]; the software path keeps them as
	// the Image's UV frame (draw() reads frame_).
	frame_.set(u0, v0, u1, v1);
}

void SkinnedBlock::offsetTo(float x, float y) {
	offsetX_ = x;
	offsetY_ = y;
	updateFrame();
}

void SkinnedBlock::offset(float x, float y) {
	offsetX_ += x;
	offsetY_ += y;
	updateFrame();
}

void SkinnedBlock::scaleUV(float x, float y) {
	scaleX_ = x;
	scaleY_ = y;
	updateFrame();
}

void SkinnedBlock::size(float w, float h) {
	// Java: this.width = w; this.height = h; updateFrame(); updateVertices();
	width = w;
	height = h;
	updateFrame();
}

}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
