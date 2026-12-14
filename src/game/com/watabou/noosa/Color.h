// SPD C++17 port -- colour helpers for the software renderer.
//
// SPD packs colours as Java ints in 0xAARRGGBB order (e.g. 0x80FF0000 is red
// at 50% opacity), so that is the representation used here too. The HAL
// (src/hal/hal.h) speaks RGB565 (0bRRRRRGGGGGGBBBBB), so this class is the
// single conversion point between the two.
//
// Port-only class: noosa itself relies on libGDX's Color and the shader. The
// arithmetic below mirrors the noosa vertex/fragment shader exactly:
//
//   out.rgb = tex.rgb * (rm, gm, bm) + (ra, ga, ba)
//   out.a   = tex.a   * am           + aa
//
// (Visual.java keeps those eight floats; see Visual::lighting().)
#pragma once

#include <cstdint>

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {

class Color {
public:
	// 0xAARRGGBB constructors. Components are clamped to 0..255.
	static uint32_t rgb(int r, int g, int b);
	static uint32_t rgba(int r, int g, int b, int a);

	static int alpha(uint32_t color);
	static int red(uint32_t color);
	static int green(uint32_t color);
	static int blue(uint32_t color);
	static uint32_t withAlpha(uint32_t color, int alpha);

	// Java/SPD int colour -> HAL RGB565. Truncating 5/6/5 conversion, the
	// usual ILI9488/ST7796 mapping.
	static uint16_t toRgb565(uint32_t argb);
	// RGB565 -> opaque 0xFFRRGGBB, expanding by bit replication
	// ((v << n) | (v >> (bits - n))), so toRgb565(fromRgb565(x)) == x.
	static uint32_t fromRgb565(uint16_t rgb565);

	// Source-over compositing in 8-bit integer math (deterministic on every
	// host; no float rounding differences). `src`'s alpha is the coverage.
	static uint32_t blend(uint32_t src, uint32_t dst);

	// Apply the noosa lighting equation to one ARGB texel. Results are
	// clamped to 0..1 like the GL pipeline does.
	static uint32_t light(uint32_t texel,
	                     float rm, float gm, float bm, float am,
	                     float ra, float ga, float ba, float aa);
};

}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
