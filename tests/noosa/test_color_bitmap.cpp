// Tests for the noosa Colour / Bitmap software foundation.
//
// WHAT THIS PINS
//  1. ARGB packing matches Java's 0xAARRGGBB int convention (the whole SPD
//     code base writes colours that way).
//  2. RGB565 conversion is the truncating 5/6/5 HAL format, and the expansion
//     is bit-replicating so toRgb565(fromRgb565(x)) == x for EVERY 16-bit value.
//  3. Source-over blending is integer-exact: opaque src wins, transparent src
//     is a no-op, 50% red over blue is the specific mixed value below.
//  4. The lighting equation is out = tex*mult + add, clamped, with the alpha
//     channel separate -- the same formula the noosa shader applies.
//  5. Bitmap bounds are safe (Java would throw; this port returns 0/ignores),
//     fillRect clips, blit composites and sub copies.

#include <cstdio>

#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Color.h"

using spd::game::com::watabou::noosa::Bitmap;
using spd::game::com::watabou::noosa::Color;

namespace {

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const char* what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what);
		++g_failures;
	}
}

void checkEq(unsigned got, unsigned want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got 0x%08X, want 0x%08X)\n", what, got, want);
		++g_failures;
	}
}

}  // namespace

int main() {
	// ---------------------------------------------------------------- 1
	checkEq(Color::rgba(0x12, 0x34, 0x56, 0x78), 0x78123456u, "rgba packing");
	checkEq(static_cast<unsigned>(Color::alpha(0x78123456u)), 0x78u, "alpha");
	checkEq(static_cast<unsigned>(Color::red(0x78123456u)), 0x12u, "red");
	checkEq(static_cast<unsigned>(Color::green(0x78123456u)), 0x34u, "green");
	checkEq(static_cast<unsigned>(Color::blue(0x78123456u)), 0x56u, "blue");
	checkEq(Color::withAlpha(0x78123456u, 0xAB), 0xAB123456u, "withAlpha keeps rgb");

	// ---------------------------------------------------------------- 2
	checkEq(Color::toRgb565(0xFFFF0000u), 0xF800u, "pure red -> 0xF800");
	checkEq(Color::toRgb565(0xFF00FF00u), 0x07E0u, "pure green -> 0x07E0");
	checkEq(Color::toRgb565(0xFF0000FFu), 0x001Fu, "pure blue -> 0x001F");
	checkEq(Color::toRgb565(0xFFFFFFFFu), 0xFFFFu, "white -> 0xFFFF");
	checkEq(Color::toRgb565(0xFF000000u), 0x0000u, "black -> 0x0000");
	{
		bool roundTrip = true;
		for (int v = 0; v < 65536; v++) {
			if (Color::toRgb565(Color::fromRgb565(static_cast<uint16_t>(v))) !=
			    static_cast<uint16_t>(v)) {
				roundTrip = false;
				break;
			}
		}
		check(roundTrip, "RGB565 round-trip for all 65536 values");
	}

	// ---------------------------------------------------------------- 3
	{
		const unsigned red = 0xFFFF0000u;
		const unsigned blue = 0xFF0000FFu;
		checkEq(Color::blend(red, blue), red, "opaque src wins");
		checkEq(Color::blend(0x00FF0000u, blue), blue, "transparent src is a no-op");
		// 0x80 alpha: r=(255*128+0*127+127)/255=128, b=(0*128+255*127+127)/255=127
		checkEq(Color::blend(0x80FF0000u, blue), 0xFF80007Fu,
		        "50% red over blue");
	}

	// ---------------------------------------------------------------- 4
	{
		const unsigned white = 0xFFFFFFFFu;
		checkEq(Color::light(white, 1, 1, 1, 1, 0, 0, 0, 0), white,
		        "identity lighting keeps the texel");
		checkEq(Color::light(white, 0.5f, 0.5f, 0.5f, 1, 0, 0, 0, 0),
		        0xFF808080u, "0.5 brightness halves rgb (rounded)");
		checkEq(Color::light(0xFF000000u, 1, 1, 1, 1, 1, 0, 0, 0),
		        0xFFFF0000u, "additive red on black");
		checkEq(Color::light(white, 1, 1, 1, 1, 0, 0, 0, -1),
		        0x00FFFFFFu, "alpha add is clamped to 0");
	}

	// ---------------------------------------------------------------- 5
	{
		Bitmap bmp(4, 3);
		checkEq(static_cast<unsigned>(bmp.width()), 4, "bitmap width");
		checkEq(static_cast<unsigned>(bmp.height()), 3, "bitmap height");
		checkEq(bmp.get(0, 0), 0, "new bitmap is transparent");

		bmp.set(1, 1, 0xFFFF0000u);
		checkEq(bmp.get(1, 1), 0xFFFF0000u, "set/get");

		// Out of bounds: Java would throw; the port is defined to return 0.
		checkEq(bmp.get(-1, 0), 0, "get out of bounds returns 0");
		bmp.set(99, 99, 0xFFFFFFFFu);  // must not crash
		checkEq(bmp.get(99, 99), 0, "set out of bounds is ignored");

		bmp.fill(0xFF00FF00u);
		checkEq(bmp.get(3, 2), 0xFF00FF00u, "fill covers the last pixel");

		bmp.fillRect(2, 1, 10, 10, 0xFF0000FFu);
		checkEq(bmp.get(2, 1), 0xFF0000FFu, "fillRect inside");
		checkEq(bmp.get(3, 2), 0xFF0000FFu, "fillRect clips to the edge");
		checkEq(bmp.get(1, 0), 0xFF00FF00u, "fillRect leaves outside untouched");

		Bitmap src(2, 2, 0xFFFF0000u);
		src.set(1, 0, 0x00000000u);  // transparent hole
		Bitmap dst(2, 2, 0xFF0000FFu);
		dst.blit(src, 0, 0);
		checkEq(dst.get(0, 0), 0xFFFF0000u, "blit opaque pixel");
		checkEq(dst.get(1, 0), 0xFF0000FFu, "blit skips transparent pixel");

		Bitmap sub = dst.sub(1, 0, 1, 2);
		checkEq(static_cast<unsigned>(sub.width()), 1, "sub width");
		checkEq(sub.get(0, 0), 0xFF0000FFu, "sub copies pixels");
	}

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("color_bitmap: all %d checks passed\n", g_checks);
	return 0;
}
