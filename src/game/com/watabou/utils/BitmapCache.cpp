// SPD C++17 port -- com.watabou.utils.BitmapCache. See BitmapCache.h.
#include "game/com/watabou/utils/BitmapCache.h"

#include <cstddef>

#include "hal/asset_io.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace utils {

// Java: private static HashMap<String,Layer> layers = new HashMap<>();
std::map<std::string, BitmapCache::Layer> BitmapCache::layers;

// Port-only: no loader until the host installs one.
BitmapCache::Loader BitmapCache::loader = nullptr;

void BitmapCache::setLoader(Loader loader) {
	BitmapCache::loader = loader;
}

bool BitmapCache::hasLoader() {
	return BitmapCache::loader != nullptr;
}

std::shared_ptr<noosa::Bitmap> BitmapCache::loadHalAsset(
    const std::string& assetName) {
	spd::hal::asset::Image image;
	const spd::hal::asset::Status status =
	    spd::hal::asset::loadPng(assetName.c_str(), image);
	if (status != spd::hal::asset::Status::Ok) {
		// The asset layer already printed the one-line loud fallback for this
		// failure; the cache reports the same null Java gets from a failed
		// Pixmap decode.
		return nullptr;
	}
	std::shared_ptr<noosa::Bitmap> bitmap =
	    std::make_shared<noosa::Bitmap>(image.width, image.height);
	std::uint32_t* dst = bitmap->data();
	for (std::size_t i = 0; i < image.pixels.size(); ++i) {
		dst[i] = image.pixels[i];
	}
	return bitmap;
}

void BitmapCache::installHalAssetLoader() {
	BitmapCache::setLoader(&BitmapCache::loadHalAsset);
}

std::shared_ptr<noosa::Bitmap> BitmapCache::get(const std::string& assetName) {
	// Java: return get( DEFAULT, assetName );
	return get(std::string(DEFAULT), assetName);
}

std::shared_ptr<noosa::Bitmap> BitmapCache::get(const std::string& layerName,
                                               const std::string& assetName) {
	// Java: create the layer when absent, otherwise fetch it.
	Layer& layer = layers[layerName];

	// Java: if (layer.containsKey( assetName )) return layer.get( assetName );
	const auto cached = layer.find(assetName);
	if (cached != layer.end()) {
		return cached->second;
	}

	// Java: try { Pixmap bmp = new Pixmap(...); layer.put(...); return bmp; }
	//       catch (Exception e) { Game.reportException(e); return null; }
	// The decode step is the injected loader; no loader means no asset source,
	// which is the same null outcome as a failed decode.
	if (loader == nullptr) {
		return nullptr;
	}
	std::shared_ptr<noosa::Bitmap> bmp = loader(assetName);
	// Java only puts the pixmap after construction succeeds, so a failure is
	// never cached. Keep that: caching null would hide a later successful load.
	if (bmp != nullptr) {
		layer.emplace(assetName, bmp);
	}
	return bmp;
}

void BitmapCache::clear(const std::string& layerName) {
	// Java: if (layers.containsKey( layerName )) { layers.get(...).clear();
	//       layers.remove( layerName ); }
	// Layer.clear() dropped every Pixmap reference (dispose); releasing the
	// shared_ptrs here does the same, then the empty layer is erased.
	const auto it = layers.find(layerName);
	if (it == layers.end()) {
		return;
	}
	it->second.clear();
	layers.erase(it);
}

void BitmapCache::clear() {
	// Java: for (Layer layer : layers.values()) layer.clear();
	//       layers.clear();
	for (auto& entry : layers) {
		entry.second.clear();
	}
	layers.clear();
}

int BitmapCache::loadedCount() {
	int count = 0;
	for (const auto& entry : layers) {
		count += static_cast<int>(entry.second.size());
	}
	return count;
}

}  // namespace utils
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
