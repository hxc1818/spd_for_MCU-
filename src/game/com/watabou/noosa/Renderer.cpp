// SPD C++17 port -- software renderer. See Renderer.h.
#include "game/com/watabou/noosa/Renderer.h"

#include <algorithm>
#include <cmath>

#include "hal/hal.h"
#include "game/com/watabou/noosa/Color.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {

Renderer::Renderer(int width, int height)
    : width_(width > 0 ? width : 0),
      height_(height > 0 ? height : 0),
      fb_(static_cast<size_t>(width_) * static_cast<size_t>(height_), 0) {
	resetClip();
}

void Renderer::resize(int width, int height) {
	if (width == width_ && height == height_) return;
	width_ = width > 0 ? width : 0;
	height_ = height > 0 ? height : 0;
	fb_.assign(static_cast<size_t>(width_) * static_cast<size_t>(height_), 0);
	resetClip();
}

void Renderer::clear(uint16_t rgb565) {
	std::fill(fb_.begin(), fb_.end(), rgb565);
	resetClip();
}

uint16_t Renderer::pixelAt(int x, int y) const {
	if (x < 0 || y < 0 || x >= width_ || y >= height_) return 0;
	return fb_[static_cast<size_t>(y) * static_cast<size_t>(width_) +
	           static_cast<size_t>(x)];
}

void Renderer::setClip(const utils::Rect& rect) {
	utils::Rect r = rect.intersect(utils::Rect(0, 0, width_, height_));
	clip_.set(r);
}

void Renderer::resetClip() {
	clip_.set(0, 0, width_, height_);
}

bool Renderer::inClip(int x, int y) const {
	return x >= clip_.left && x < clip_.right &&
	       y >= clip_.top && y < clip_.bottom;
}

void Renderer::blendPixel(int x, int y, uint32_t argb) {
	if (!inClip(x, y)) return;
	const int sa = Color::alpha(argb);
	if (sa == 0) return;
	const size_t i = static_cast<size_t>(y) * static_cast<size_t>(width_) +
	                 static_cast<size_t>(x);
	const uint32_t dst = Color::fromRgb565(fb_[i]);

	if (blendMode_ == BlendMode::Normal) {
		// GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA (Blending.setNormalMode).
		fb_[i] = Color::toRgb565(Color::blend(argb, dst));
	} else {
		// GL_SRC_ALPHA, GL_ONE (Blending.setLightMode): the source contributes
		// src.rgb * src.a, the destination passes through unchanged, and the
		// sum saturates (GL clamps to 1.0). 8-bit integer math, same rounding
		// as Color::blend. The destination is always opaque (RGB565), so the
		// result's alpha is opaque too.
		const int r = std::min(255, (Color::red(argb) * sa + 127) / 255 +
		                            Color::red(dst));
		const int g = std::min(255, (Color::green(argb) * sa + 127) / 255 +
		                            Color::green(dst));
		const int b = std::min(255, (Color::blue(argb) * sa + 127) / 255 +
		                            Color::blue(dst));
		fb_[i] = Color::toRgb565(Color::rgba(r, g, b, 255));
	}
}

void Renderer::drawTexture(const Texture& texture, const utils::RectF& frame,
                           float quadWidth, float quadHeight,
                           const Transform2D& model, const Camera& camera,
                           bool flipHorizontal, bool flipVertical,
                           const Lighting& lighting) {
	const Bitmap& bitmap = texture.bitmap();
	if (bitmap.isEmpty() || frame.width() <= 0.0f || frame.height() <= 0.0f) return;

	// The Image's local quad spans [0, quadWidth] x [0, quadHeight]; the model
	// matrix already carries scale/rotation/origin, exactly like the GL path.
	const float quadW = quadWidth;
	const float quadH = quadHeight;
	if (quadW <= 0.0f || quadH <= 0.0f) return;

	// screen = camera( model( local ) )
	const Transform2D full = camera.renderTransform().multiply(model);
	Transform2D inv;
	if (!full.invert(inv)) return;

	// Bounding box of the transformed quad, clipped to the framebuffer.
	float minX = 0, minY = 0, maxX = 0, maxY = 0;
	{
		float px[4], py[4];
		full.transformPoint(0, 0, px[0], py[0]);
		full.transformPoint(quadW, 0, px[1], py[1]);
		full.transformPoint(quadW, quadH, px[2], py[2]);
		full.transformPoint(0, quadH, px[3], py[3]);
		minX = maxX = px[0];
		minY = maxY = py[0];
		for (int i = 1; i < 4; i++) {
			minX = std::min(minX, px[i]);
			maxX = std::max(maxX, px[i]);
			minY = std::min(minY, py[i]);
			maxY = std::max(maxY, py[i]);
		}
	}

	// Clamp in float space BEFORE casting to int: a huge (or infinite, or NaN)
	// coordinate would otherwise make the int cast undefined behaviour. NaN
	// fails every comparison, so the guard rejects it too.
	const float bx0 = std::max(minX, static_cast<float>(clip_.left));
	const float by0 = std::max(minY, static_cast<float>(clip_.top));
	const float bx1 = std::min(maxX, static_cast<float>(clip_.right));
	const float by1 = std::min(maxY, static_cast<float>(clip_.bottom));
	if (!(bx0 < bx1) || !(by0 < by1)) return;

	const int x0 = static_cast<int>(std::floor(bx0));
	const int y0 = static_cast<int>(std::floor(by0));
	const int x1 = static_cast<int>(std::ceil(bx1));
	const int y1 = static_cast<int>(std::ceil(by1));
	if (x0 >= x1 || y0 >= y1) return;

	const float texW = static_cast<float>(bitmap.width());
	const float texH = static_cast<float>(bitmap.height());
	const float u0 = frame.left;
	const float v0 = frame.top;
	const float du = frame.right - frame.left;
	const float dv = frame.bottom - frame.top;

	for (int py = y0; py < y1; py++) {
		for (int px = x0; px < x1; px++) {
			float lx = 0, ly = 0;
			inv.transformPoint(static_cast<float>(px) + 0.5f,
			                   static_cast<float>(py) + 0.5f, lx, ly);
			if (lx < 0.0f || ly < 0.0f || lx >= quadW || ly >= quadH) continue;

			const float u = lx / quadW;
			const float v = ly / quadH;

			const float fx = (u0 + (flipHorizontal ? (1.0f - u) : u) * du) * texW;
			const float fy = (v0 + (flipVertical ? (1.0f - v) : v) * dv) * texH;

			const int sx = static_cast<int>(std::floor(fx));
			const int sy = static_cast<int>(std::floor(fy));
			const uint32_t texel = bitmap.get(sx, sy);
			if (Color::alpha(texel) == 0) continue;

			const uint32_t lit = Color::light(texel,
			                                 lighting.rm, lighting.gm, lighting.bm, lighting.am,
			                                 lighting.ra, lighting.ga, lighting.ba, lighting.aa);
			blendPixel(px, py, lit);
		}
	}
}

void Renderer::fill(const utils::Rect& rect, uint32_t argb) {
	const utils::Rect r = rect.intersect(clip_);
	for (int y = r.top; y < r.bottom; y++) {
		for (int x = r.left; x < r.right; x++) {
			blendPixel(x, y, argb);
		}
	}
}

int Renderer::present() {
	HalDisplayCaps caps{};
	hal_display_caps(&caps);

	// The HAL interprets a band as caps.width tightly-packed pixels per row.
	// Committing our buffer under a different geometry would shear the image,
	// so refuse instead of silently drawing garbage.
	if (caps.width != width_ || (caps.height > 0 && caps.height < height_)) {
		return HAL_ERR_INVAL;
	}

	int band = caps.band_height > 0 ? caps.band_height : height_;
	const int commitH = (caps.height > 0 && caps.height < height_) ? caps.height : height_;

	for (int y = 0; y < commitH; y += band) {
		const int y1 = std::min(y + band, commitH);
		const int rc = hal_display_commit_band(
		    y, y1, fb_.data() + static_cast<size_t>(y) * static_cast<size_t>(width_));
		if (rc != HAL_OK) return rc;
	}

	const int rc = hal_display_present();
	if (rc == HAL_ERR_UNSUPPORTED) return HAL_OK;
	return rc;
}

}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
