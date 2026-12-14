// SPD C++17 port -- colour helpers. See Color.h.
#include "game/com/watabou/noosa/Color.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {

namespace {

int clamp255(int v) {
	return v < 0 ? 0 : (v > 255 ? 255 : v);
}

float clamp01(float v) {
	return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v);
}

int toByte(float v) {
	// Java's narrowing float -> int gives 0 for NaN and saturates; match it
	// so a NaN lighting uniform cannot become undefined behaviour.
	if (v != v) return 0;
	if (v >= 1.0f) return 255;
	if (v <= 0.0f) return 0;
	// Round-half-up, matching the 8-bit framebuffer quantisation GL does.
	return static_cast<int>(v * 255.0f + 0.5f);
}

}  // namespace

uint32_t Color::rgb(int r, int g, int b) {
	return rgba(r, g, b, 255);
}

uint32_t Color::rgba(int r, int g, int b, int a) {
	return (static_cast<uint32_t>(clamp255(a)) << 24) |
	       (static_cast<uint32_t>(clamp255(r)) << 16) |
	       (static_cast<uint32_t>(clamp255(g)) << 8) |
	       static_cast<uint32_t>(clamp255(b));
}

int Color::alpha(uint32_t color) { return static_cast<int>((color >> 24) & 0xFFu); }
int Color::red(uint32_t color)   { return static_cast<int>((color >> 16) & 0xFFu); }
int Color::green(uint32_t color) { return static_cast<int>((color >> 8) & 0xFFu); }
int Color::blue(uint32_t color)  { return static_cast<int>(color & 0xFFu); }

uint32_t Color::withAlpha(uint32_t color, int a) {
	return (color & 0x00FFFFFFu) | (static_cast<uint32_t>(clamp255(a)) << 24);
}

uint16_t Color::toRgb565(uint32_t argb) {
	const uint16_t r = static_cast<uint16_t>(red(argb) >> 3);
	const uint16_t g = static_cast<uint16_t>(green(argb) >> 2);
	const uint16_t b = static_cast<uint16_t>(blue(argb) >> 3);
	return static_cast<uint16_t>((r << 11) | (g << 5) | b);
}

uint32_t Color::fromRgb565(uint16_t rgb565) {
	const int r5 = (rgb565 >> 11) & 0x1F;
	const int g6 = (rgb565 >> 5) & 0x3F;
	const int b5 = rgb565 & 0x1F;
	const int r = (r5 << 3) | (r5 >> 2);
	const int g = (g6 << 2) | (g6 >> 4);
	const int b = (b5 << 3) | (b5 >> 2);
	return rgba(r, g, b, 255);
}

uint32_t Color::blend(uint32_t src, uint32_t dst) {
	const int sa = alpha(src);
	if (sa == 255) return src;
	if (sa == 0) return dst;
	const int ia = 255 - sa;
	const int r = (red(src) * sa + red(dst) * ia + 127) / 255;
	const int g = (green(src) * sa + green(dst) * ia + 127) / 255;
	const int b = (blue(src) * sa + blue(dst) * ia + 127) / 255;
	const int a = sa + (alpha(dst) * ia + 127) / 255;
	return rgba(r, g, b, a);
}

uint32_t Color::light(uint32_t texel,
                      float rm, float gm, float bm, float am,
                      float ra, float ga, float ba, float aa) {
	const float tr = static_cast<float>(red(texel)) / 255.0f;
	const float tg = static_cast<float>(green(texel)) / 255.0f;
	const float tb = static_cast<float>(blue(texel)) / 255.0f;
	const float ta = static_cast<float>(alpha(texel)) / 255.0f;

	const float r = clamp01(tr * rm + ra);
	const float g = clamp01(tg * gm + ga);
	const float b = clamp01(tb * bm + ba);
	const float a = clamp01(ta * am + aa);
	return rgba(toByte(r), toByte(g), toByte(b), toByte(a));
}

}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
