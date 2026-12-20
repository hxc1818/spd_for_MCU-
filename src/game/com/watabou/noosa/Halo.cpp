// SPD C++17 port -- com.watabou.noosa.Halo. See Halo.h.
#include "game/com/watabou/noosa/Halo.h"

#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Texture.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {

namespace {

// Source-over blend of one pixel, matching Pixmap's drawing of
// 0xFFFFFF08 (white, alpha 8) onto the accumulating circle stack.
void blendPixel(Bitmap& bmp, int x, int y, uint32_t color) {
	if (x < 0 || y < 0 || x >= bmp.width() || y >= bmp.height()) return;

	const uint32_t dst = bmp.get(x, y);

	const uint32_t sa = (color >> 24) & 0xFF;
	if (sa == 0) return;

	const uint32_t sr = (color >> 16) & 0xFF;
	const uint32_t sg = (color >> 8) & 0xFF;
	const uint32_t sb = color & 0xFF;

	const uint32_t da = (dst >> 24) & 0xFF;
	const uint32_t dr = (dst >> 16) & 0xFF;
	const uint32_t dg = (dst >> 8) & 0xFF;
	const uint32_t db = dst & 0xFF;

	// outA = srcA + dstA * (1 - srcA)
	const uint32_t outA = sa + da * (255 - sa) / 255;
	if (outA == 0) {
		bmp.set(x, y, 0);
		return;
	}

	// Straight-alpha source-over, rounded like libGDX's integer blender.
	const uint32_t outR = (sr * sa + dr * da * (255 - sa) / 255) / outA;
	const uint32_t outG = (sg * sa + dg * da * (255 - sa) / 255) / outA;
	const uint32_t outB = (sb * sa + db * da * (255 - sa) / 255) / outA;

	bmp.set(x, y, (outA << 24) | (outR << 16) | (outG << 8) | outB);
}

// Java: pixmap.fillCircle( RADIUS, RADIUS, RADIUS - i )
void fillCircle(Bitmap& bmp, int cx, int cy, int r, uint32_t color) {
	const int r2 = r * r;
	for (int dy = -r; dy <= r; ++dy) {
		for (int dx = -r; dx <= r; ++dx) {
			if (dx * dx + dy * dy <= r2) {
				blendPixel(bmp, cx + dx, cy + dy, color);
			}
		}
	}
}

// Java's TextureCache.create(CACHE_KEY, ...) block in the Halo constructor.
spd::Ref<Texture> haloTexture() {
	static spd::Ref<Texture> texture;
	if (texture) return texture;

	const int size = 2 * Halo::RADIUS + 1;
	auto bmp = spd::makeRef<Bitmap>(size, size);  // transparent
	// Java: pixmap.setColor( 0xFFFFFF08 ); for (int i = 0; i < RADIUS; i += 2)
	//         pixmap.fillCircle( RADIUS, RADIUS, RADIUS - i );
	// 0xFFFFFF08 is RGBA8888; the port stores 0xAARRGGBB.
	for (int i = 0; i < Halo::RADIUS; i += 2) {
		fillCircle(*bmp, Halo::RADIUS, Halo::RADIUS, Halo::RADIUS - i,
		           0x08FFFFFFu);
	}

	texture = spd::makeRef<Texture>(bmp);
	// Java builds this through TextureCache.create(), which filters LINEAR
	// (TextureCache.java:94) -- the glow is sampled bilinearly.
	texture->filter(Texture::Filter::LINEAR);
	return texture;
}

}  // namespace

Halo::Halo() : Image() {
	// Java: texture( CACHE_KEY );
	setTexture(haloTexture());
}

Halo::Halo(float radiusValue, int color, float brightnessValue) : Halo() {
	// Java: hardlight( color ); alpha( this.brightness = brightness );
	//         radius( radius );
	hardlight(color);
	alpha(brightnessValue);
	radius(radiusValue);
}

Halo& Halo::point(float px, float py) {
	// Java: this.x = x - (width()/2f); this.y = y - (height()/2f);
	x = px - widthScaled() / 2.0f;
	y = py - heightScaled() / 2.0f;
	return *this;
}

void Halo::alpha(float value) {
	brightness_ = value;
	Visual::alpha(value);
}

void Halo::radius(float value) {
	// Java: scale.set( (this.radius = value) / RADIUS );
	radius_ = value;
	scale.set(radius_ / static_cast<float>(RADIUS));
}

}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
