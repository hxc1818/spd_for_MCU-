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
#include <string>

#include "compat/compat.h"
#include "game/com/watabou/noosa/Bitmap.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {

class Texture {
public:
	// Java: com.watabou.glwrap.Texture.NEAREST / LINEAR, kept per SmartTexture.
	// SmartTexture(Pixmap) defaults to NEAREST; TextureCache.createGradient()
	// and TextureCache.create() switch to LINEAR (the gradients Flare/Archs/
	// TitleBackground sample).
	enum class Filter { NEAREST, LINEAR };

	Texture() = default;
	explicit Texture(const spd::Ref<Bitmap>& bitmap);

	int width() const;
	int height() const;

	// Java: SmartTexture.filter( int minMode, int maxMode ). The game always
	// passes the same mode twice, so one flag is enough; the software renderer
	// (Renderer) reads it to choose nearest vs bilinear sampling.
	void filter(Filter mode) { filter_ = mode; }
	Filter filter() const { return filter_; }
	// TODO(Wave 44 lane C; updated Wave 63 lane C): effects/Flare.cpp's
	// gradient fan and noosa/Halo now filter LINEAR like Java's TextureCache.
	// The Java call sites still outside this lane's files are
	// ui/GradientTexture.h (Archs/TitleBackground), scenes/SurfaceScene,
	// scenes/InterlevelScene, scenes/HeroSelectScene, scenes/AlchemyScene and
	// tiles/FogOfWar; they should call filter(Filter::LINEAR) on the textures
	// they build. The renderer side is implemented.

	const Bitmap& bitmap() const;
	Bitmap& bitmap();
	const spd::Ref<Bitmap>& bitmapRef() const { return bitmap_; }

	// Java: TextureCache.createSolid( int color ) -- one cached 1x1 texture
	// per colour, so ColorBlock instances of the same colour share it.
	static spd::Ref<Texture> solid(uint32_t color);

	// Java: TextureCache.get( Object src ) for the String case: resolve a
	// logical asset path (sprites/rat.png) through BitmapCache, wrap the decoded
	// bitmap once and cache it under the same name. Returns nullptr when the
	// asset is unavailable (no loader installed, missing file or bad PNG) --
	// the headless-safe stand-in for Java's failed Pixmap decode, which also
	// never caches a failure.
	static spd::Ref<Texture> get(const std::string& assetName);

	// Java: TextureCache.contains( Object key ).
	static bool contains(const std::string& key);

	// Java: TextureCache.clear() -- drops every cached texture. The bitmaps
	// stay alive while BitmapCache still holds them.
	static void clear();

	// Java: SmartTexture.uvRect(...) returns normalised UVs. Image keeps its
	// frame in UV space like the Java code; this converts to texel space for
	// the software rasteriser.
	void uvRect(int left, int top, int right, int bottom,
	            float& u0, float& v0, float& u1, float& v1) const;

private:
	spd::Ref<Bitmap> bitmap_;
	Filter filter_ = Filter::NEAREST;
};

}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
