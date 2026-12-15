// Tests for the TextureFilm port.
//
// WHAT THIS PINS
//  1. Grid slicing order: id = row * cols + col, UVs normalised by texture size.
//  2. width(id)/height(id) convert a frame back to texels.
//  3. The full-texture constructor registers Java's `null` key, and missing
//     ids return nullptr (Java's null).
//  4. add(id, left, top, right, bottom) converts texels to UVs.
//  5. The atlas constructor slices a patch, keeping the atlas dimensions and
//     shifting by the patch origin.
//  6. The size-only constructor builds the same grid without a texture.
//
// No gtest: plain checks and a nonzero exit.

#include <cmath>
#include <cstdio>

#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/noosa/TextureFilm.h"
#include "game/com/watabou/utils/RectF.h"

using spd::game::com::watabou::noosa::Bitmap;
using spd::game::com::watabou::noosa::Texture;
using spd::game::com::watabou::noosa::TextureFilm;
using spd::game::com::watabou::utils::RectF;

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

void checkEqInt(int got, int want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %d, want %d)\n", what, got, want);
		++g_failures;
	}
}

void checkNear(float got, float want, const char* what) {
	++g_checks;
	if (std::fabs(got - want) > 1e-6f) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what,
		             static_cast<double>(got), static_cast<double>(want));
		++g_failures;
	}
}

void checkRect(const RectF* got, float l, float t, float r, float b,
               const char* what) {
	++g_checks;
	if (got == nullptr) {
		std::fprintf(stderr, "FAIL: %s (missing frame)\n", what);
		++g_failures;
		return;
	}
	if (std::fabs(got->left - l) > 1e-6f || std::fabs(got->top - t) > 1e-6f ||
	    std::fabs(got->right - r) > 1e-6f ||
	    std::fabs(got->bottom - b) > 1e-6f) {
		std::fprintf(stderr,
		             "FAIL: %s (got %f,%f,%f,%f want %f,%f,%f,%f)\n", what,
		             static_cast<double>(got->left),
		             static_cast<double>(got->top),
		             static_cast<double>(got->right),
		             static_cast<double>(got->bottom), static_cast<double>(l),
		             static_cast<double>(t), static_cast<double>(r),
		             static_cast<double>(b));
		++g_failures;
	}
}

}  // namespace

int main() {
	// 8x4 texture, sliced into 2x2 cells: 4 columns, 2 rows.
	auto bmp = spd::makeRef<Bitmap>(8, 4, 0xFF000000u);
	auto tex = spd::makeRef<Texture>(bmp);

	TextureFilm film(tex, 2, 2);

	checkEqInt(film.texWidth(), 8, "texWidth comes from the texture");
	checkEqInt(film.texHeight(), 4, "texHeight comes from the texture");

	// Row-major: id = row*cols + col.
	checkRect(film.get(0), 0.0f, 0.0f, 0.25f, 0.5f, "frame 0 top-left");
	checkRect(film.get(3), 0.75f, 0.0f, 1.0f, 0.5f, "frame 3 top-right");
	checkRect(film.get(4), 0.0f, 0.5f, 0.25f, 1.0f, "frame 4 bottom-left");
	checkRect(film.get(7), 0.75f, 0.5f, 1.0f, 1.0f, "frame 7 bottom-right");

	checkNear(film.width(0), 2.0f, "width(id) is back in texels");
	checkNear(film.height(7), 2.0f, "height(id) is back in texels");

	// Out of range: Java's HashMap returns null.
	check(film.get(-1) == nullptr, "negative id is missing");
	check(film.get(8) == nullptr, "id past the grid is missing");

	// Full-texture constructor: only the null key exists.
	TextureFilm full(tex);
	checkRect(full.getNull(), 0.0f, 0.0f, 1.0f, 1.0f,
	          "full texture under the null key");
	check(full.get(0) == nullptr, "full texture has no integer frame 0");
	checkEqInt(TextureFilm::NULL_KEY, INT32_MIN, "null key sentinel");

	// add(id, left, top, right, bottom) divides by the texture size.
	film.add(100, 2, 2, 4, 4);
	checkRect(film.get(100), 0.25f, 0.5f, 0.5f, 1.0f,
	          "add(texels) converts to UVs");

	// Arbitrary (non-grid) integer ids are legal keys.
	film.add(-5, RectF(0.0f, 0.0f, 0.5f, 0.5f));
	checkRect(film.get(-5), 0.0f, 0.0f, 0.5f, 0.5f, "negative id can be added");

	// Atlas constructor: slice the top-right 2x2 patch (frame 3) into 1x1
	// cells. The patch is 2x2 texels, so 2 cols x 2 rows, shifted by (0.75, 0).
	TextureFilm patch(film, 3, 1, 1);
	checkEqInt(patch.texWidth(), 8, "atlas keeps texWidth");
	checkEqInt(patch.texHeight(), 4, "atlas keeps texHeight");
	checkRect(patch.get(0), 0.75f, 0.0f, 0.875f, 0.25f,
	          "patch frame 0 at the patch origin");
	checkRect(patch.get(3), 0.875f, 0.25f, 1.0f, 0.5f,
	          "patch frame 3 at the patch bottom-right");

	// Size-only constructor: same grid, no texture needed.
	TextureFilm sized(8, 4, 2, 2);
	checkRect(sized.get(5), 0.25f, 0.5f, 0.5f, 1.0f, "size-only grid frame 5");
	checkNear(sized.width(5), 2.0f, "size-only width(id)");

	// The film is a value type: a copy keeps every frame.
	TextureFilm copy = film;
	checkRect(copy.get(100), 0.25f, 0.5f, 0.5f, 1.0f, "copy keeps frames");

	// A non-divisible texture truncates the grid, like Java's int division.
	auto oddBmp = spd::makeRef<Bitmap>(7, 5, 0xFF000000u);
	auto oddTex = spd::makeRef<Texture>(oddBmp);
	TextureFilm odd(oddTex, 3, 2);
	check(odd.get(0) != nullptr, "odd grid frame 0 exists");
	// cols = 7/3 = 2, rows = 5/2 = 2 -> ids 0..3, id 4 missing.
	check(odd.get(3) != nullptr, "odd grid last frame exists");
	check(odd.get(4) == nullptr, "odd grid truncates leftover texels");

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("texture_film: all %d checks passed\n", g_checks);
	return 0;
}
