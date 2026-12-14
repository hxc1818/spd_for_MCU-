// SPD C++17 port -- software texture.
//
// Java: com.watabou.gltextures.SmartTexture (a GL texture plus its Bitmap).
// The port keeps the same two pieces -- a shared Bitmap and its dimensions --
// but there is no GL handle: Image samples the Bitmap directly through
// Renderer.
//
// Textures are shared by reference (spd::Ref<Bitmap>) because the same
// texture backs many Images (a whole tile sheet, one solid colour block, ...).
#pragma once

#include <cstdint>
#include <map>

#include "compat/compat.h"
#include "game/com/watabou/noosa/Bitmap.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {

class Texture {
public:
	Texture() = default;
	explicit Texture(const spd::Ref<Bitmap>& bitmap);

	int width() const;
	int height() const;

	const Bitmap& bitmap() const;
	Bitmap& bitmap();
	const spd::Ref<Bitmap>& bitmapRef() const { return bitmap_; }

	// Java: TextureCache.createSolid( int color ) -- one cached 1x1 texture
	// per colour, so ColorBlock instances of the same colour share it.
	static spd::Ref<Texture> solid(uint32_t color);

	// Java: SmartTexture.uvRect(...) returns normalised UVs. Image keeps its
	// frame in UV space like the Java code; this converts to texel space for
	// the software rasteriser.
	void uvRect(int left, int top, int right, int bottom,
	            float& u0, float& v0, float& u1, float& v1) const;

private:
	spd::Ref<Bitmap> bitmap_;
};

}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
