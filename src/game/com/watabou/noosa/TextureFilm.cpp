// SPD C++17 port -- com.watabou.noosa.TextureFilm. See TextureFilm.h.
#include "game/com/watabou/noosa/TextureFilm.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {

TextureFilm::TextureFilm(const spd::Ref<Texture>& texture) {
	// Java: TextureCache.get( tx ) then texWidth/texHeight from the SmartTexture.
	SPD_ASSERT(texture != nullptr, "TextureFilm: null texture");
	texWidth_ = texture != nullptr ? texture->width() : 0;
	texHeight_ = texture != nullptr ? texture->height() : 0;

	// Java: add( null, FULL ).
	addNull(utils::RectF(0, 0, 1, 1));
}

TextureFilm::TextureFilm(const spd::Ref<Texture>& texture, int frameWidth)
    : TextureFilm(texture, frameWidth,
                  texture != nullptr ? texture->height() : 0) {}

TextureFilm::TextureFilm(const spd::Ref<Texture>& texture, int frameWidth,
                         int frameHeight) {
	SPD_ASSERT(texture != nullptr, "TextureFilm: null texture");
	texWidth_ = texture != nullptr ? texture->width() : 0;
	texHeight_ = texture != nullptr ? texture->height() : 0;

	SPD_ASSERT(frameWidth > 0 && frameHeight > 0,
	           "TextureFilm: frame size must be positive (Java would divide by zero)");
	const int cols = frameWidth > 0 ? texWidth_ / frameWidth : 0;
	const int rows = frameHeight > 0 ? texHeight_ / frameHeight : 0;
	sliceGrid(frameWidth, frameHeight, cols, rows, utils::RectF(0, 0, 0, 0));
}

TextureFilm::TextureFilm(const TextureFilm& atlas, int key, int frameWidth,
                         int frameHeight) {
	texWidth_ = atlas.texWidth_;
	texHeight_ = atlas.texHeight_;

	const utils::RectF* patch = atlas.get(key);
	// Java would NPE on a missing key; the port has no exceptions, so it
	// asserts (an empty film is left behind only for the optimizer).
	SPD_ASSERT(patch != nullptr, "TextureFilm: atlas has no such key");
	if (patch == nullptr) return;

	SPD_ASSERT(frameWidth > 0 && frameHeight > 0,
	           "TextureFilm: frame size must be positive");
	// Java: (int)(width(patch) / width) -- float division, truncating cast.
	const int cols = frameWidth > 0
	                     ? static_cast<int>(atlas.width(*patch) /
	                                        static_cast<float>(frameWidth))
	                     : 0;
	const int rows = frameHeight > 0
	                     ? static_cast<int>(atlas.height(*patch) /
	                                        static_cast<float>(frameHeight))
	                     : 0;
	sliceGrid(frameWidth, frameHeight, cols, rows, *patch);
}

TextureFilm::TextureFilm(int txWidth, int txHeight, int frameWidth,
                         int frameHeight) {
	texWidth_ = txWidth;
	texHeight_ = txHeight;

	SPD_ASSERT(frameWidth > 0 && frameHeight > 0,
	           "TextureFilm: frame size must be positive");
	const int cols = frameWidth > 0 ? texWidth_ / frameWidth : 0;
	const int rows = frameHeight > 0 ? texHeight_ / frameHeight : 0;
	sliceGrid(frameWidth, frameHeight, cols, rows, utils::RectF(0, 0, 0, 0));
}

void TextureFilm::sliceGrid(int frameWidth, int frameHeight, int cols, int rows,
                            const utils::RectF& origin) {
	// Java:
	//   float uw = (float)width / texWidth;
	//   float vh = (float)height / texHeight;
	//   for (int i = 0; i < rows; i++)
	//     for (int j = 0; j < cols; j++)
	//       add( i * cols + j, new RectF( j*uw, i*vh, (j+1)*uw, (i+1)*vh ) );
	// The atlas form then shifts each rect by the patch origin.
	const float uw = static_cast<float>(frameWidth) / static_cast<float>(texWidth_);
	const float vh = static_cast<float>(frameHeight) / static_cast<float>(texHeight_);
	for (int i = 0; i < rows; i++) {
		for (int j = 0; j < cols; j++) {
			utils::RectF rect(j * uw, i * vh, (j + 1) * uw, (i + 1) * vh);
			rect.shift(origin.left, origin.top);
			add(i * cols + j, rect);
		}
	}
}

void TextureFilm::add(int id, const utils::RectF& rect) {
	// erase+emplace instead of map[id] = rect: RectF has a user-declared copy
	// constructor, so its implicit copy assignment is deprecated
	// (-Wdeprecated-copy). Same "put" semantics, no assignment.
	frames_.erase(id);
	frames_.emplace(id, rect);
}

void TextureFilm::add(int id, float left, float top, float right,
                      float bottom) {
	// Java divides by the int texWidth/texHeight; the operands widen to float.
	add(id, utils::RectF(left / static_cast<float>(texWidth_),
	                     top / static_cast<float>(texHeight_),
	                     right / static_cast<float>(texWidth_),
	                     bottom / static_cast<float>(texHeight_)));
}

const utils::RectF* TextureFilm::get(int id) const {
	const auto it = frames_.find(id);
	return it == frames_.end() ? nullptr : &it->second;
}

float TextureFilm::width(int id) const {
	const utils::RectF* frame = get(id);
	SPD_ASSERT(frame != nullptr, "TextureFilm::width: missing frame id");
	return frame != nullptr ? width(*frame) : 0.0f;
}

float TextureFilm::height(int id) const {
	const utils::RectF* frame = get(id);
	SPD_ASSERT(frame != nullptr, "TextureFilm::height: missing frame id");
	return frame != nullptr ? height(*frame) : 0.0f;
}

float TextureFilm::width(const utils::RectF& frame) const {
	// Java: return frame.width() * texWidth;
	return frame.width() * static_cast<float>(texWidth_);
}

float TextureFilm::height(const utils::RectF& frame) const {
	// Java: return frame.height() * texHeight;
	return frame.height() * static_cast<float>(texHeight_);
}

}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
