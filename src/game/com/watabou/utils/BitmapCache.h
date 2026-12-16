// SPD C++17 port -- com.watabou.utils.BitmapCache (SPN v4.0.3)
//
// Faithful port of
//   SPD-classes/src/main/java/com/watabou/utils/BitmapCache.java
//
// WHAT THIS IS: a process-wide cache of decoded bitmaps keyed by layer name and
// asset name. get() loads an asset the first time and returns the same Bitmap
// afterwards; clear() drops one layer (or everything) and releases it.
//
// PORT NOTES
//   * libGDX's Pixmap is replaced by noosa::Bitmap (software ARGB32 buffer,
//     pixels 0xAARRGGBB), held through std::shared_ptr. Java's
//     Pixmap.dispose() is a shared_ptr release: when the cache drops its last
//     reference the bitmap is freed.
//   * ASSET LOADING IS A SEAM. Java decodes via Gdx.files.internal() and
//     `new Pixmap( FileHandle )`; the C++ asset pipeline is not libGDX and is
//     not part of this file. setLoader() installs a function that turns an
//     asset name into a bitmap (PNG decoder, procedural generator, ...). Until
//     one is installed get() returns nullptr -- exactly Java's outcome when
//     `new Pixmap(...)` throws (it reports the exception and returns null).
//   * FAILED LOADS ARE NOT CACHED. Java only puts the pixmap after it has been
//     constructed, so an exception never stores a null. The port keeps that:
//     a null result is returned but not cached, so a later successful load is
//     not hidden by an earlier failure.
//   * Java's `HashMap<String,Layer>` and `Layer extends HashMap<Object,Pixmap>`
//     become std::map. Layers are created on demand, mirroring containsKey/
//     put/get.
#pragma once

#include <map>
#include <memory>
#include <string>

#include "game/com/watabou/noosa/Bitmap.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace utils {

class BitmapCache {
public:
	// Java: private static final String DEFAULT = "__default";
	static constexpr const char* DEFAULT = "__default";

	// Port-only: how an asset name becomes a Bitmap. The C++ asset pipeline is
	// not libGDX, so the decode step is injected by the caller.
	using Loader = std::shared_ptr<noosa::Bitmap> (*)(const std::string& assetName);

	// Port-only: install the asset loader (nullptr disables loading).
	static void setLoader(Loader loader);

	// Port-only: true when a loader is installed. Callers that would only
	// fall back on a failed load (the bitmap font) use this to skip the
	// lookup entirely before boot installs the HAL loader.
	static bool hasLoader();

	// Port-only: the HAL-backed loader - asset_manifest.h resolves the name,
	// the HAL Files group reads the staged bytes and the PNG decoder in
	// hal/asset_io.h turns them into ARGB32 pixels. Returns null (and lets the
	// asset layer print its one-line loud fallback) when the asset is absent,
	// stale or undecodable - exactly Java's null Pixmap outcome.
	static std::shared_ptr<noosa::Bitmap> loadHalAsset(
	    const std::string& assetName);

	// Port-only: make loadHalAsset() the process-wide loader. The game's
	// Assets bootstrap should call this once; until Assets is ported, callers
	// (tests, tools) install it explicitly.
	static void installHalAssetLoader();

	// Java: public static Pixmap get( String assetName )
	static std::shared_ptr<noosa::Bitmap> get(const std::string& assetName);

	// Java: public static Pixmap get( String layerName, String assetName )
	static std::shared_ptr<noosa::Bitmap> get(const std::string& layerName,
	                                         const std::string& assetName);

	// Java: public static void clear( String layerName )
	static void clear(const std::string& layerName);

	// Java: public static void clear()
	static void clear();

	// Port-only: bitmaps currently cached across all layers (tests / leak
	// checks). Java has no equivalent because Pixmap owns native memory.
	static int loadedCount();

private:
	// Java: private static class Layer extends HashMap<Object,Pixmap>
	// Layer.clear() disposed every pixmap; here clearing the map releases the
	// shared_ptr references.
	using Layer = std::map<std::string, std::shared_ptr<noosa::Bitmap>>;

	// Java: private static HashMap<String,Layer> layers = new HashMap<>();
	static std::map<std::string, Layer> layers;

	// Port-only loader seam; see setLoader().
	static Loader loader;
};

}  // namespace utils
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
