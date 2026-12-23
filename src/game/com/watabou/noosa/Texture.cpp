// SPD C++17 port -- software texture. See Texture.h.
#include "game/com/watabou/noosa/Texture.h"

#include <cstdio>
#include <cstdlib>
#include <map>
#include <memory>
#include <string>

#include "game/com/watabou/noosa/Color.h"
#include "game/com/watabou/utils/BitmapCache.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {

namespace {

// Java: private static HashMap<Object,SmartTexture> all. One cache for both
// solids and asset-backed textures, keyed exactly like Java ("1x1:" + color
// for solids, the asset path otherwise). Function-local so there is no
// static-initialisation-order dependency.
std::map<std::string, spd::Ref<Texture>>& cache() {
	static std::map<std::string, spd::Ref<Texture>> all;
	return all;
}

}  // namespace

Texture::Texture(const spd::Ref<Bitmap>& bitmap) : bitmap_(bitmap) {}

int Texture::width() const { return bitmap_ ? bitmap_->width() : 0; }
int Texture::height() const { return bitmap_ ? bitmap_->height() : 0; }

const Bitmap& Texture::bitmap() const {
	// A default-constructed texture is empty, never null-dereferenced: return
	// a shared empty bitmap instead of asserting. Image::draw checks width().
	static const Bitmap kEmpty;
	return bitmap_ ? *bitmap_ : kEmpty;
}

Bitmap& Texture::bitmap() {
	static Bitmap kEmpty;
	return bitmap_ ? *bitmap_ : kEmpty;
}

spd::Ref<Texture> Texture::solid(uint32_t color) {
	// Java: final String key = "1x1:" + color; -- the same shared cache as
	// get(String), so a colour texture and an asset can never collide.
	char keyBuf[24];
	std::snprintf(keyBuf, sizeof(keyBuf), "1x1:%d",
	              static_cast<int32_t>(color));
	const std::string key(keyBuf);

	auto& all = cache();
	const auto it = all.find(key);
	if (it != all.end()) return it->second;
	auto bmp = spd::makeRef<Bitmap>(1, 1, color);
	auto tex = spd::makeRef<Texture>(bmp);
	all.emplace(key, tex);
	return tex;
}

spd::Ref<Texture> Texture::get(const std::string& assetName) {
	// Java:
	//   if (all.containsKey( src )) return all.get( src );
	//   else if (src instanceof SmartTexture) return (SmartTexture)src;
	//   else { SmartTexture tx = new SmartTexture( getBitmap( src ) );
	//          all.put( src, tx ); return tx; }
	// The String case is the only Object form the port needs; callers that
	// already hold a Texture pass it directly instead of round-tripping.
	auto& all = cache();
	const auto it = all.find(assetName);
	if (it != all.end()) return it->second;

	// Java getBitmap(String) decodes through Gdx.files; the port resolves the
	// same logical path through BitmapCache's HAL loader.
	const std::shared_ptr<Bitmap> bitmap =
	    utils::BitmapCache::get(assetName);
	// Diagnostic: SPD_TRACE_ASSETS=1 prints every texture resolution (once
	// per name) so a placeholder fallback can be traced to its asset.
	if (std::getenv("SPD_TRACE_ASSETS") != nullptr) {
		static std::map<std::string, bool> traced;
		if (traced.find(assetName) == traced.end()) {
			traced[assetName] = true;
			std::fprintf(stderr, "[tex] %s -> %s\n", assetName.c_str(),
			             bitmap != nullptr ? "ok" : "NULL");
		}
	}
	if (bitmap == nullptr) {
		// A failed decode is never cached, exactly like Java (the exception
		// leaves `all` untouched, so a later load can still succeed).
		return nullptr;
	}

	spd::Ref<Texture> tex = spd::makeRef<Texture>(bitmap);
	all.emplace(assetName, tex);
	return tex;
}

bool Texture::contains(const std::string& key) {
	const auto& all = cache();
	return all.find(key) != all.end();
}

void Texture::clear() {
	// Java: for (Texture txt : all.values()) txt.delete(); all.clear();
	// Releasing the Ref<Texture>s frees the wrappers; the underlying Bitmaps
	// stay alive while BitmapCache holds them.
	cache().clear();
}

void Texture::uvRect(int left, int top, int right, int bottom,
                     float& u0, float& v0, float& u1, float& v1) const {
	// Normalised exactly like SmartTexture.uvRect: texel coordinates divided
	// by the texture size, so a caller can keep using Java's UV convention.
	const float w = static_cast<float>(width());
	const float h = static_cast<float>(height());
	u0 = w == 0.0f ? 0.0f : static_cast<float>(left) / w;
	v0 = h == 0.0f ? 0.0f : static_cast<float>(top) / h;
	u1 = w == 0.0f ? 0.0f : static_cast<float>(right) / w;
	v1 = h == 0.0f ? 0.0f : static_cast<float>(bottom) / h;
}

}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
