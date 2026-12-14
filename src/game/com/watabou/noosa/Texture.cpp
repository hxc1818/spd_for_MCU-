// SPD C++17 port -- software texture. See Texture.h.
#include "game/com/watabou/noosa/Texture.h"

#include "game/com/watabou/noosa/Color.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {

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
	// Function-local static: no static-initialisation-order dependency, and
	// the cache lives for the whole program like Java's TextureCache.
	static std::map<uint32_t, spd::Ref<Texture>> cache;
	auto it = cache.find(color);
	if (it != cache.end()) return it->second;
	auto bmp = spd::makeRef<Bitmap>(1, 1, color);
	auto tex = spd::makeRef<Texture>(bmp);
	cache[color] = tex;
	return tex;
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
