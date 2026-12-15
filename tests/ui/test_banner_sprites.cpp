// Tests for the effects BannerSprites port.
//
// WHAT THIS PINS
//  1. Every BannerSprites::Type returns a non-null Image over the supplied
//     banners texture.
//  2. The Image frame is exactly Java's uvRect for that Type (normalised by
//     the texture size), and the derived width/height are the texel sizes to
//     within the float32 round-trip error.
//  3. The UV rects are texture-size independent: a twice-as-large texture
//     produces half-sized normalised UVs but the same texel rectangle.

#include <cmath>
#include <cstdio>
#include <limits>

#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/BannerSprites.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/utils/RectF.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::effects::BannerSprites;
using spd::game::com::watabou::noosa::Bitmap;
using spd::game::com::watabou::noosa::Image;
using spd::game::com::watabou::noosa::Texture;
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

// The frame is stored as normalised UVs (texel / texture size) and the image
// width/height are derived back from it by multiplying by the texture size
// (Image::frame), so the round trip is only exact to a few float32 ULPs --
// Java's SmartTexture.uvRect + Image.frame( RectF ) has the identical error.
// An absolute epsilon is the wrong tolerance: GAME_OVER's 35 texels on the
// 225px atlas lands ~3 ULPs above 35.0f. Allow a small ULP window instead.
bool withinUlps(float got, float want, int ulps) {
	if (got == want) return true;
	float lo = want;
	float hi = want;
	for (int i = 0; i < ulps; ++i) {
		lo = std::nextafter(lo, -std::numeric_limits<float>::infinity());
		hi = std::nextafter(hi, std::numeric_limits<float>::infinity());
	}
	return got >= lo && got <= hi;
}

void checkNear(float got, float want, const char* what) {
	++g_checks;
	if (!withinUlps(got, want, 8)) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what,
		             static_cast<double>(got), static_cast<double>(want));
		++g_failures;
	}
}

struct Case {
	BannerSprites::Type type;
	int left;
	int top;
	int right;
	int bottom;
	const char* name;
};

// BannerSprites.java (:41-58), in source order.
const Case kCases[] = {
    {BannerSprites::Type::TITLE_PORT, 0, 0, 139, 100, "TITLE_PORT"},
    {BannerSprites::Type::TITLE_GLOW_PORT, 139, 0, 278, 100,
     "TITLE_GLOW_PORT"},
    {BannerSprites::Type::TITLE_LAND, 0, 100, 240, 157, "TITLE_LAND"},
    {BannerSprites::Type::TITLE_GLOW_LAND, 240, 100, 480, 157,
     "TITLE_GLOW_LAND"},
    {BannerSprites::Type::BOSS_SLAIN, 0, 157, 127, 225, "BOSS_SLAIN"},
    {BannerSprites::Type::GAME_OVER, 128, 157, 256, 192, "GAME_OVER"},
};

}  // namespace

int main() {
	// The real banners atlas is 480x225: every rect above fits inside it.
	const int texW = 480;
	const int texH = 225;
	auto banners = spd::makeRef<Texture>(
	    spd::makeRef<Bitmap>(texW, texH, 0xFFFFFFFFu));

	for (const Case& c : kCases) {
		char label[96];

		auto icon = BannerSprites::get(c.type, banners);
		std::snprintf(label, sizeof(label), "%s returns an image", c.name);
		check(icon != nullptr, label);
		if (icon == nullptr) continue;

		std::snprintf(label, sizeof(label), "%s keeps the banners texture",
		              c.name);
		check(icon->texture == banners, label);

		const RectF frame = icon->frame();
		std::snprintf(label, sizeof(label), "%s frame left", c.name);
		checkNear(frame.left, static_cast<float>(c.left) / texW, label);
		std::snprintf(label, sizeof(label), "%s frame top", c.name);
		checkNear(frame.top, static_cast<float>(c.top) / texH, label);
		std::snprintf(label, sizeof(label), "%s frame right", c.name);
		checkNear(frame.right, static_cast<float>(c.right) / texW, label);
		std::snprintf(label, sizeof(label), "%s frame bottom", c.name);
		checkNear(frame.bottom, static_cast<float>(c.bottom) / texH, label);

		std::snprintf(label, sizeof(label), "%s image width", c.name);
		checkNear(icon->width, static_cast<float>(c.right - c.left), label);
		std::snprintf(label, sizeof(label), "%s image height", c.name);
		checkNear(icon->height, static_cast<float>(c.bottom - c.top), label);
	}

	// UV normalisation follows the supplied texture, not a hard-coded atlas.
	auto doubled = spd::makeRef<Texture>(
	    spd::makeRef<Bitmap>(texW * 2, texH * 2, 0xFFFFFFFFu));
	auto scaled = BannerSprites::get(BannerSprites::Type::TITLE_PORT, doubled);
	check(scaled != nullptr, "doubled texture returns an image");
	if (scaled != nullptr) {
		const RectF frame = scaled->frame();
		checkNear(frame.right, 139.0f / (texW * 2), "UVs normalise by width");
		checkNear(frame.bottom, 100.0f / (texH * 2),
		          "UVs normalise by height");
		checkNear(scaled->width, 139.0f, "texel width is texture independent");
		checkNear(scaled->height, 100.0f,
		          "texel height is texture independent");
	}

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("banner_sprites: all %d checks passed\n", g_checks);
	return 0;
}
