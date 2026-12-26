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

namespace {

// One directed screen-space edge a->b of a triangle, stored as the affine
// edge function w(p) = a * p.x + b * p.y + c.
struct Edge {
	float a = 0;
	float b = 0;
	float c = 0;
	bool topLeft = false;
};

inline Edge makeEdge(float ax, float ay, float bx, float by) {
	Edge e;
	// w(p) is cross(b - a, p - a), the same orientation as the signed area
	// below, so the triangle interior is the w >= 0 side.
	e.a = ay - by;
	e.b = bx - ax;
	e.c = ax * by - ay * bx;
	// GL's top-left fill rule in screen space (y grows downward): of two
	// triangles sharing an edge, the one whose directed edge goes down (or
	// left along a horizontal edge) owns the pixels exactly on it. The two
	// triangles sharing an edge evaluate exactly opposite w values (IEEE
	// negation is exact and rounding is symmetric), so exactly one claims a
	// seam pixel: no gap and no double blend.
	const float dx = bx - ax;
	const float dy = by - ay;
	e.topLeft = dy > 0.0f || (dy == 0.0f && dx < 0.0f);
	return e;
}

inline float edgeValue(const Edge& e, float px, float py) {
	return e.a * px + e.b * py + e.c;
}

inline bool insideEdge(float w, bool topLeft) {
	return w > 0.0f || (w == 0.0f && topLeft);
}

// Bilinear texel fetch for a LINEAR-filtered texture, in texel space (fx/fy
// are exactly what the nearest path feeds to Bitmap::get). GL maps texel i to
// the window [i, i+1) with its centre at i + 0.5, so the fractional position
// is (f - 0.5). Edges clamp (CLAMP_TO_EDGE): every texture the game creates
// wraps CLAMP (SmartTexture's default and TextureCache's explicit gradient
// wrap), so a sample can never fall off the bitmap.
//
// The channels are interpolated independently (the game's textures are not
// premultiplied), horizontally first and then vertically, with round-half-up
// quantization -- the same rounding Color::light uses. Nearest sampling and
// the final RGB565 conversion (Color::toRgb565) are untouched.
inline uint16_t packRgb565(uint32_t argb) {
	return static_cast<uint16_t>((((argb >> 16) & 0xF8u) << 8) |
	                             (((argb >> 8) & 0xFCu) << 3) |
	                             ((argb & 0xF8u) >> 3));
}

inline int clamp255Fast(int v) {
	return v < 0 ? 0 : (v > 255 ? 255 : v);
}

inline float clamp01Fast(float v) {
	return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v);
}

inline int toByteFast(float v) {
	if (v != v) return 0;
	if (v >= 1.0f) return 255;
	if (v <= 0.0f) return 0;
	return static_cast<int>(v * 255.0f + 0.5f);
}

inline uint32_t lightPixelFast(uint32_t texel, const Lighting& l) {
	const float tr = static_cast<float>((texel >> 16) & 0xFFu) / 255.0f;
	const float tg = static_cast<float>((texel >> 8) & 0xFFu) / 255.0f;
	const float tb = static_cast<float>(texel & 0xFFu) / 255.0f;
	const float ta = static_cast<float>((texel >> 24) & 0xFFu) / 255.0f;

	const uint32_t r = static_cast<uint32_t>(toByteFast(clamp01Fast(tr * l.rm + l.ra)));
	const uint32_t g = static_cast<uint32_t>(toByteFast(clamp01Fast(tg * l.gm + l.ga)));
	const uint32_t b = static_cast<uint32_t>(toByteFast(clamp01Fast(tb * l.bm + l.ba)));
	const uint32_t a = static_cast<uint32_t>(toByteFast(clamp01Fast(ta * l.am + l.aa)));
	return (a << 24) | (r << 16) | (g << 8) | b;
}

inline void writePixelFast(uint16_t& dstSlot, uint32_t argb,
                           Renderer::BlendMode mode) {
	const int sa = static_cast<int>((argb >> 24) & 0xFFu);
	if (sa == 0) return;
	if (mode == Renderer::BlendMode::Normal && sa == 255) {
		dstSlot = packRgb565(argb);
		return;
	}
	const uint16_t dst565 = dstSlot;
	const int r5 = (dst565 >> 11) & 0x1F;
	const int g6 = (dst565 >> 5) & 0x3F;
	const int b5 = dst565 & 0x1F;
	const int dr = (r5 << 3) | (r5 >> 2);
	const int dg = (g6 << 2) | (g6 >> 4);
	const int db = (b5 << 3) | (b5 >> 2);

	const int sr = static_cast<int>((argb >> 16) & 0xFFu);
	const int sg = static_cast<int>((argb >> 8) & 0xFFu);
	const int sb = static_cast<int>(argb & 0xFFu);

	if (mode == Renderer::BlendMode::Normal) {
		const int ia = 255 - sa;
		const uint32_t r = static_cast<uint32_t>((sr * sa + dr * ia + 127) / 255);
		const uint32_t g = static_cast<uint32_t>((sg * sa + dg * ia + 127) / 255);
		const uint32_t b = static_cast<uint32_t>((sb * sa + db * ia + 127) / 255);
		dstSlot = packRgb565(0xFF000000u | (r << 16) | (g << 8) | b);
	} else {
		const uint32_t r = static_cast<uint32_t>(std::min(255, (sr * sa + 127) / 255 + dr));
		const uint32_t g = static_cast<uint32_t>(std::min(255, (sg * sa + 127) / 255 + dg));
		const uint32_t b = static_cast<uint32_t>(std::min(255, (sb * sa + 127) / 255 + db));
		dstSlot = packRgb565(0xFF000000u | (r << 16) | (g << 8) | b);
	}
}

inline int floorToIntFast(float x) {
	if (x >= -2147483000.0f && x <= 2147483000.0f) {
		const int i = static_cast<int>(x);
		return static_cast<float>(i) > x ? (i - 1) : i;
	}
	return static_cast<int>(std::floor(x));
}

inline int wrapModFast(int v, int size, int mask) {
	if (mask >= 0) return v & mask;
	const int m = v % size;
	return m < 0 ? m + size : m;
}

inline uint32_t fetchTexel(const uint32_t* pixels, int w, int h, int sx, int sy) {
	if (sx < 0 || sy < 0 || sx >= w || sy >= h) return 0u;
	return pixels[static_cast<size_t>(sy) * static_cast<size_t>(w) +
	              static_cast<size_t>(sx)];
}

inline uint32_t bilinearLerpColor(uint32_t c00, uint32_t c10,
                                  uint32_t c01, uint32_t c11,
                                  float tx, float ty) {
	const auto lerp = [tx, ty](int a00, int a10, int a01, int a11) {
		const float top = static_cast<float>(a00) +
		                  (static_cast<float>(a10) - static_cast<float>(a00)) * tx;
		const float bottom = static_cast<float>(a01) +
		                     (static_cast<float>(a11) - static_cast<float>(a01)) * tx;
		return clamp255Fast(static_cast<int>(top + (bottom - top) * ty + 0.5f));
	};
	const uint32_t r = static_cast<uint32_t>(lerp(
	    static_cast<int>((c00 >> 16) & 0xFFu),
	    static_cast<int>((c10 >> 16) & 0xFFu),
	    static_cast<int>((c01 >> 16) & 0xFFu),
	    static_cast<int>((c11 >> 16) & 0xFFu)));
	const uint32_t g = static_cast<uint32_t>(lerp(
	    static_cast<int>((c00 >> 8) & 0xFFu),
	    static_cast<int>((c10 >> 8) & 0xFFu),
	    static_cast<int>((c01 >> 8) & 0xFFu),
	    static_cast<int>((c11 >> 8) & 0xFFu)));
	const uint32_t b = static_cast<uint32_t>(lerp(
	    static_cast<int>(c00 & 0xFFu),
	    static_cast<int>(c10 & 0xFFu),
	    static_cast<int>(c01 & 0xFFu),
	    static_cast<int>(c11 & 0xFFu)));
	const uint32_t a = static_cast<uint32_t>(lerp(
	    static_cast<int>((c00 >> 24) & 0xFFu),
	    static_cast<int>((c10 >> 24) & 0xFFu),
	    static_cast<int>((c01 >> 24) & 0xFFu),
	    static_cast<int>((c11 >> 24) & 0xFFu)));
	return (a << 24) | (r << 16) | (g << 8) | b;
}

uint32_t sampleBilinear(const uint32_t* pixels, int w, int h,
                        float fx, float fy, bool repeat = false) {
	const float x = fx - 0.5f;
	const float y = fy - 0.5f;
	const int xi = static_cast<int>(std::floor(x));
	const int yi = static_cast<int>(std::floor(y));
	const float tx = x - static_cast<float>(xi);
	const float ty = y - static_cast<float>(yi);

	const auto wrapCoord = [repeat](int c, int size) {
		if (repeat && size > 0) {
			const int m = c % size;
			return m < 0 ? m + size : m;
		}
		return std::min(std::max(c, 0), size - 1);
	};
	const int tx0 = wrapCoord(xi, w);
	const int tx1 = wrapCoord(xi + 1, w);
	const int ty0 = wrapCoord(yi, h);
	const int ty1 = wrapCoord(yi + 1, h);

	const uint32_t c00 = fetchTexel(pixels, w, h, tx0, ty0);
	const uint32_t c10 = fetchTexel(pixels, w, h, tx1, ty0);
	const uint32_t c01 = fetchTexel(pixels, w, h, tx0, ty1);
	const uint32_t c11 = fetchTexel(pixels, w, h, tx1, ty1);
	if (c00 == c10 && c00 == c01 && c00 == c11) return c00;
	return bilinearLerpColor(c00, c10, c01, c11, tx, ty);
}

}  // namespace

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
	// Also clip to the camera's screen viewport for non-fullscreen cameras
	// (Window / ScrollPane sub-cameras).
	int clipL = clip_.left;
	int clipT = clip_.top;
	int clipR = clip_.right;
	int clipB = clip_.bottom;
	if (!camera.fullScreen) {
		clipL = std::max(clipL, camera.x);
		clipT = std::max(clipT, camera.y);
		clipR = std::min(clipR, camera.x + camera.screenWidth);
		clipB = std::min(clipB, camera.y + camera.screenHeight);
	}
	const float bx0 = std::max(minX, static_cast<float>(clipL));
	const float by0 = std::max(minY, static_cast<float>(clipT));
	const float bx1 = std::min(maxX, static_cast<float>(clipR));
	const float by1 = std::min(maxY, static_cast<float>(clipB));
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

	// Java samples through GL_LINEAR for textures created by
	// TextureCache.createGradient()/create(); everything else stays NEAREST.
	const bool linear = texture.filter() == Texture::Filter::LINEAR;
	const bool repeat = texture.wrap() == Texture::Wrap::REPEAT;
	const bool identityLight =
	    lighting.rm == 1.0f && lighting.gm == 1.0f &&
	    lighting.bm == 1.0f && lighting.am == 1.0f &&
	    lighting.ra == 0.0f && lighting.ga == 0.0f &&
	    lighting.ba == 0.0f && lighting.aa == 0.0f;
	const uint32_t* const texPixels = bitmap.data();
	const int bw = bitmap.width();
	const int bh = bitmap.height();
	const int bwMask = (bw > 0 && (bw & (bw - 1)) == 0) ? (bw - 1) : -1;
	const int bhMask = (bh > 0 && (bh & (bh - 1)) == 0) ? (bh - 1) : -1;
	const float invQuadW = 1.0f / quadW;
	const float invQuadH = 1.0f / quadH;
	uint16_t* const fbData = fb_.data();
	const BlendMode mode = blendMode_;

	if (inv.b == 0.0f && inv.c == 0.0f) {
		// Axis-aligned fast path (bit-exact with the general path below).
		for (int py = y0; py < y1; py++) {
			const float ly = inv.d * (static_cast<float>(py) + 0.5f) + inv.f;
			if (ly < 0.0f || ly >= quadH) continue;

			const float v = ly * invQuadH;
			const float fy =
			    (v0 + (flipVertical ? (1.0f - v) : v) * dv) * texH;
			uint16_t* const dstRow =
			    fbData + static_cast<size_t>(py) * static_cast<size_t>(width_);

			if (!linear) {
				int sy = 0;
				if (!repeat) {
					if (!(fy >= 0.0f && fy < texH)) continue;
					sy = static_cast<int>(fy);
				} else {
					if (bh <= 0) continue;
					sy = wrapModFast(floorToIntFast(fy), bh, bhMask);
				}
				const uint32_t* const srcRow =
				    texPixels + static_cast<size_t>(sy) * static_cast<size_t>(bw);

				for (int px = x0; px < x1; px++) {
					const float lx =
					    inv.a * (static_cast<float>(px) + 0.5f) + inv.e;
					if (lx < 0.0f || lx >= quadW) continue;

					const float u = lx * invQuadW;
					const float fx =
					    (u0 + (flipHorizontal ? (1.0f - u) : u) * du) * texW;
					int sx = 0;
					if (!repeat) {
						if (!(fx >= 0.0f && fx < texW)) continue;
						sx = static_cast<int>(fx);
					} else {
						if (bw <= 0) continue;
						sx = wrapModFast(floorToIntFast(fx), bw, bwMask);
					}

					const uint32_t texel = srcRow[static_cast<size_t>(sx)];
					if ((texel >> 24) == 0u) continue;
					const uint32_t lit =
					    identityLight ? texel : lightPixelFast(texel, lighting);
					writePixelFast(dstRow[static_cast<size_t>(px)], lit, mode);
				}
			} else {
				const float yf = fy - 0.5f;
				const int yi = floorToIntFast(yf);
				const float ty = yf - static_cast<float>(yi);
				int ty0 = yi;
				int ty1 = yi + 1;
				if (repeat && bh > 0) {
					ty0 = wrapModFast(ty0, bh, bhMask);
					ty1 = wrapModFast(ty1, bh, bhMask);
				} else {
					ty0 = std::min(std::max(ty0, 0), bh - 1);
					ty1 = std::min(std::max(ty1, 0), bh - 1);
				}
				const uint32_t* const srcRow0 =
				    texPixels + static_cast<size_t>(ty0) * static_cast<size_t>(bw);
				const uint32_t* const srcRow1 =
				    texPixels + static_cast<size_t>(ty1) * static_cast<size_t>(bw);

				for (int px = x0; px < x1; px++) {
					const float lx =
					    inv.a * (static_cast<float>(px) + 0.5f) + inv.e;
					if (lx < 0.0f || lx >= quadW) continue;

					const float u = lx * invQuadW;
					const float fx =
					    (u0 + (flipHorizontal ? (1.0f - u) : u) * du) * texW;
					const float xf = fx - 0.5f;
					const int xi = floorToIntFast(xf);
					const float tx = xf - static_cast<float>(xi);
					int tx0 = xi;
					int tx1 = xi + 1;
					if (repeat && bw > 0) {
						tx0 = wrapModFast(tx0, bw, bwMask);
						tx1 = wrapModFast(tx1, bw, bwMask);
					} else {
						tx0 = std::min(std::max(tx0, 0), bw - 1);
						tx1 = std::min(std::max(tx1, 0), bw - 1);
					}
					const uint32_t c00 = srcRow0[static_cast<size_t>(tx0)];
					const uint32_t c10 = srcRow0[static_cast<size_t>(tx1)];
					const uint32_t c01 = srcRow1[static_cast<size_t>(tx0)];
					const uint32_t c11 = srcRow1[static_cast<size_t>(tx1)];
					const uint32_t texel =
					    (c00 == c10 && c00 == c01 && c00 == c11)
					        ? c00
					        : bilinearLerpColor(c00, c10, c01, c11, tx, ty);
					if ((texel >> 24) == 0u) continue;
					const uint32_t lit =
					    identityLight ? texel : lightPixelFast(texel, lighting);
					writePixelFast(dstRow[static_cast<size_t>(px)], lit, mode);
				}
			}
		}
		return;
	}

	for (int py = y0; py < y1; py++) {
		uint16_t* const dstRow =
		    fbData + static_cast<size_t>(py) * static_cast<size_t>(width_);
		for (int px = x0; px < x1; px++) {
			float lx = 0, ly = 0;
			inv.transformPoint(static_cast<float>(px) + 0.5f,
			                   static_cast<float>(py) + 0.5f, lx, ly);
			if (lx < 0.0f || ly < 0.0f || lx >= quadW || ly >= quadH) continue;

			const float u = lx * invQuadW;
			const float v = ly * invQuadH;

			const float fx = (u0 + (flipHorizontal ? (1.0f - u) : u) * du) * texW;
			const float fy = (v0 + (flipVertical ? (1.0f - v) : v) * dv) * texH;

			uint32_t texel = 0;
			if (linear) {
				texel = sampleBilinear(texPixels, bw, bh, fx, fy, repeat);
			} else {
				int sx = static_cast<int>(std::floor(fx));
				int sy = static_cast<int>(std::floor(fy));
				if (repeat) {
					if (bw > 0) {
						sx %= bw;
						if (sx < 0) sx += bw;
					}
					if (bh > 0) {
						sy %= bh;
						if (sy < 0) sy += bh;
					}
				}
				texel = fetchTexel(texPixels, bw, bh, sx, sy);
			}
			if ((texel >> 24) == 0u) continue;

			const uint32_t lit =
			    identityLight ? texel : lightPixelFast(texel, lighting);
			writePixelFast(dstRow[static_cast<size_t>(px)], lit, mode);
		}
	}
}

void Renderer::drawTriangles(const Texture& texture,
                             const float* vertexData, int vertexCount,
                             const uint16_t* indexData, int indexCount,
                             const Transform2D& model, const Camera& camera,
                             const Lighting& lighting) {
	const Bitmap& bitmap = texture.bitmap();
	if (bitmap.isEmpty() || vertexData == nullptr || indexData == nullptr) return;
	if (vertexCount <= 0 || indexCount < 3) return;

	// screen = camera( model( local ) ), the same composition drawTexture uses.
	const Transform2D full = camera.renderTransform().multiply(model);

	const float texW = static_cast<float>(bitmap.width());
	const float texH = static_cast<float>(bitmap.height());

	// Same filter flag as the quad path (Flare's gradient fan is the main
	// LINEAR user here).
	const bool linear = texture.filter() == Texture::Filter::LINEAR;
	const uint32_t* const texPixels = bitmap.data();
	const int bw = bitmap.width();
	const int bh = bitmap.height();

	// Float copies of the scissor bounds: the bbox is clamped in float space
	// before it is cast to int (same reasoning as drawTexture). Also clip to
	// the camera's screen viewport for non-fullscreen cameras.
	int clipL = clip_.left;
	int clipT = clip_.top;
	int clipR = clip_.right;
	int clipB = clip_.bottom;
	if (!camera.fullScreen) {
		clipL = std::max(clipL, camera.x);
		clipT = std::max(clipT, camera.y);
		clipR = std::min(clipR, camera.x + camera.screenWidth);
		clipB = std::min(clipB, camera.y + camera.screenHeight);
	}
	const float clipLeft = static_cast<float>(clipL);
	const float clipTop = static_cast<float>(clipT);
	const float clipRight = static_cast<float>(clipR);
	const float clipBottom = static_cast<float>(clipB);

	// GL_TRIANGLES: complete triples only, like glDrawElements.
	for (int i = 0; i + 2 < indexCount; i += 3) {
		const int i0 = static_cast<int>(indexData[i]);
		const int i1 = static_cast<int>(indexData[i + 1]);
		const int i2 = static_cast<int>(indexData[i + 2]);
		if (i0 >= vertexCount || i1 >= vertexCount || i2 >= vertexCount) continue;

		const float* v0 = vertexData + static_cast<size_t>(i0) * 4;
		const float* v1 = vertexData + static_cast<size_t>(i1) * 4;
		const float* v2 = vertexData + static_cast<size_t>(i2) * 4;

		float sx0 = 0, sy0 = 0, sx1 = 0, sy1 = 0, sx2 = 0, sy2 = 0;
		full.transformPoint(v0[0], v0[1], sx0, sy0);
		full.transformPoint(v1[0], v1[1], sx1, sy1);
		full.transformPoint(v2[0], v2[1], sx2, sy2);

		// Skip non-finite vertices (NaN/inf would make the int cast below
		// undefined behaviour), then clamp the survivors into a guard band
		// around the framebuffer: a vertex at 1e30 would otherwise overflow
		// the edge-function products to inf/NaN even though the visible part
		// of the triangle is tiny. 1024 screens is far enough out that the
		// clamped edges are indistinguishable inside the clip rect.
		if (!std::isfinite(sx0) || !std::isfinite(sy0) ||
		    !std::isfinite(sx1) || !std::isfinite(sy1) ||
		    !std::isfinite(sx2) || !std::isfinite(sy2)) {
			continue;
		}
		const float guard =
		    static_cast<float>(std::max(width_, height_) + 1) * 1024.0f;
		const auto guardCoord = [guard](float value) {
			return value < -guard ? -guard : (value > guard ? guard : value);
		};
		sx0 = guardCoord(sx0); sy0 = guardCoord(sy0);
		sx1 = guardCoord(sx1); sy1 = guardCoord(sy1);
		sx2 = guardCoord(sx2); sy2 = guardCoord(sy2);

		float tu0 = v0[2], tv0 = v0[3];
		float tu1 = v1[2], tv1 = v1[3];
		float tu2 = v2[2], tv2 = v2[3];

		// Signed area (twice the triangle area). Degenerate triangles cover
		// no pixel.
		float area = (sx1 - sx0) * (sy2 - sy0) - (sy1 - sy0) * (sx2 - sx0);
		if (area == 0.0f) continue;

		// Normalise the winding so the interior is always w >= 0.
		if (area < 0.0f) {
			std::swap(sx1, sx2);
			std::swap(sy1, sy2);
			std::swap(tu1, tu2);
			std::swap(tv1, tv2);
			area = -area;
		}

		const Edge e0 = makeEdge(sx1, sy1, sx2, sy2);
		const Edge e1 = makeEdge(sx2, sy2, sx0, sy0);
		const Edge e2 = makeEdge(sx0, sy0, sx1, sy1);
		const float invArea = 1.0f / area;

		// Bounding box of the transformed triangle, clipped to the scissor.
		const float minX = std::min(sx0, std::min(sx1, sx2));
		const float maxX = std::max(sx0, std::max(sx1, sx2));
		const float minY = std::min(sy0, std::min(sy1, sy2));
		const float maxY = std::max(sy0, std::max(sy1, sy2));

		const float bx0 = std::max(minX, clipLeft);
		const float by0 = std::max(minY, clipTop);
		const float bx1 = std::min(maxX, clipRight);
		const float by1 = std::min(maxY, clipBottom);
		if (!(bx0 < bx1) || !(by0 < by1)) continue;

		const int x0 = static_cast<int>(std::floor(bx0));
		const int y0 = static_cast<int>(std::floor(by0));
		const int x1 = static_cast<int>(std::ceil(bx1));
		const int y1 = static_cast<int>(std::ceil(by1));
		if (x0 >= x1 || y0 >= y1) continue;

		for (int py = y0; py < y1; py++) {
			const float fy = static_cast<float>(py) + 0.5f;
			for (int px = x0; px < x1; px++) {
				const float fx = static_cast<float>(px) + 0.5f;

				const float w0 = edgeValue(e0, fx, fy);
				if (!insideEdge(w0, e0.topLeft)) continue;
				const float w1 = edgeValue(e1, fx, fy);
				if (!insideEdge(w1, e1.topLeft)) continue;
				const float w2 = edgeValue(e2, fx, fy);
				if (!insideEdge(w2, e2.topLeft)) continue;

				// Barycentric weights: affine in screen space, so no
				// perspective division is needed (the transform is 2D).
				const float l0 = w0 * invArea;
				const float l1 = w1 * invArea;
				const float l2 = w2 * invArea;

				const float u = l0 * tu0 + l1 * tu1 + l2 * tu2;
				const float v = l0 * tv0 + l1 * tv1 + l2 * tv2;
				// Interior pixels are convex combinations of the vertex
				// UVs; this guard only rejects rounding blow-ups and keeps
				// the float -> int casts below defined.
				if (!(u >= 0.0f && u <= 1.0f && v >= 0.0f && v <= 1.0f)) continue;

				const uint32_t texel =
				    linear ? sampleBilinear(texPixels, bw, bh, u * texW, v * texH)
				           : fetchTexel(texPixels, bw, bh,
				                        static_cast<int>(u * texW),
				                        static_cast<int>(v * texH));
				if (Color::alpha(texel) == 0) continue;

				blendPixel(px, py,
				           Color::light(texel,
				                        lighting.rm, lighting.gm,
				                        lighting.bm, lighting.am,
				                        lighting.ra, lighting.ga,
				                        lighting.ba, lighting.aa));
			}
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
