// SPD C++17 port -- the TextureCache.createGradient() helper the Archs and
// TitleBackground darkness overlays use (SPN v4.0.3).
//
// Java: com.watabou.gltextures.TextureCache.createGradient( int... colors )
// builds an N x 1 RGBA8888 pixmap holding the stop colours, uploads it with
// LINEAR filtering and CLAMP wrapping, and the overlays stretch it over the
// whole component (Image width = N, height = 1; scale.x = height/N and
// scale.y = width with angle 90 -- see Archs.layout()).
//
// The port keeps Java's N x 1 orientation but bakes the ramp: the stops are
// interpolated per channel -- straight alpha, which is exactly what GL_LINEAR
// does -- across kRows texels, and the texture is then marked
// Texture::Filter::LINEAR so the renderer's bilinear sampling matches Java's
// upload. The higher resolution keeps nearest sampling band-free too, and the
// overlays' layout math is unchanged apart from dividing by kRows where Java
// divides by the stop count.
//
// The interpolation is piecewise linear with the stops evenly spaced over
// [0, 1] (GL's texel-centre mapping over N texels), rounded half up per
// channel.
#pragma once

#include <cstdint>
#include <initializer_list>

#include "compat/compat.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/Texture.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

class GradientTexture {
public:
	// The baked ramp resolution: enough texels that nearest sampling shows no
	// visible banding at the sizes the title/arch overlays use.
	static constexpr int kRows = 256;

	// Java: TextureCache.createGradient( colors... )
	static spd::Ref<watabou::noosa::Image> create(
	    std::initializer_list<uint32_t> colors) {
		const int n = static_cast<int>(colors.size());
		SPD_ASSERT(n > 0, "GradientTexture::create: no colours");

		auto bitmap = spd::makeRef<watabou::noosa::Bitmap>(kRows, 1);
		const uint32_t* stops = colors.begin();

		if (n == 1) {
			for (int i = 0; i < kRows; ++i) {
				bitmap->set(i, 0, stops[0]);
			}
		} else {
			for (int i = 0; i < kRows; ++i) {
				// Position along the stop list: stop k sits at k/(n-1).
				const float t = static_cast<float>(i) /
				                static_cast<float>(kRows - 1) *
				                static_cast<float>(n - 1);
				int k = static_cast<int>(t);
				if (k > n - 2) k = n - 2;
				const float f = t - static_cast<float>(k);
				bitmap->set(i, 0, lerpArgb(stops[k], stops[k + 1], f));
			}
		}

		spd::Ref<watabou::noosa::Texture> texture =
		    spd::makeRef<watabou::noosa::Texture>(bitmap);
		// Java: TextureCache.createGradient uploads with LINEAR filtering
		// (the software Renderer does bilinear sampling when the texture
		// asks for it).
		texture->filter(watabou::noosa::Texture::Filter::LINEAR);
		return spd::makeRef<watabou::noosa::Image>(texture);
	}

private:
	static uint32_t lerpChannel(uint32_t a, uint32_t b, float f) {
		const float v = static_cast<float>(a) +
		                (static_cast<float>(b) - static_cast<float>(a)) * f;
		return static_cast<uint32_t>(v + 0.5f);
	}

	// Per-channel lerp of two 0xAARRGGBB colours (straight alpha).
	static uint32_t lerpArgb(uint32_t c0, uint32_t c1, float f) {
		const uint32_t a = lerpChannel((c0 >> 24) & 0xFFu, (c1 >> 24) & 0xFFu, f);
		const uint32_t r = lerpChannel((c0 >> 16) & 0xFFu, (c1 >> 16) & 0xFFu, f);
		const uint32_t g = lerpChannel((c0 >> 8) & 0xFFu, (c1 >> 8) & 0xFFu, f);
		const uint32_t b = lerpChannel(c0 & 0xFFu, c1 & 0xFFu, f);
		return (a << 24) | (r << 16) | (g << 8) | b;
	}
};

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
