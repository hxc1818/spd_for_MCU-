// SPD C++17 port -- com.watabou.noosa.TextureFilm (SPN v4.0.3)
//
// Faithful port of
//   shattered-pixel-dungeon/SPD-classes/src/main/java/com/watabou/noosa/TextureFilm.java
//
// A TextureFilm is a lookup table from an id to a normalised RectF inside a
// texture: a tile sheet sliced into a grid, a patch of an atlas, or a single
// full-texture frame. Image::frame() consumes the RectF directly, so a film is
// pure data and needs no GL.
//
// KEY TYPE: Java keys the HashMap by Object. Every SPD call site uses an
// Integer id (tile index, icon index, ...); the one non-integer key is the
// `null` the single-argument constructor installs for the full texture. C++
// keeps the same table as `std::map<int, RectF>` and spells Java's null key as
// NULL_KEY (INT32_MIN), which no real id can be. addNull()/getNull() are the
// readable aliases.
//
// MISSING IDS: Java's get() returns null; the port returns nullptr, so callers
// keep the same null check. width(id)/height(id) propagate it as Java's NPE
// would -- they assert instead of dereferencing null silently.
#pragma once

#include <cstdint>
#include <map>

#include "compat/compat.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/utils/RectF.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {

class TextureFilm {
public:
	// Java: the `null` key used by TextureFilm(Object tx) for the full frame.
	static constexpr int NULL_KEY = INT32_MIN;

	// Java: public TextureFilm( Object tx ) -- full-texture frame under null.
	explicit TextureFilm(const spd::Ref<Texture>& texture);

	// Java: public TextureFilm( SmartTexture texture, int width )
	TextureFilm(const spd::Ref<Texture>& texture, int frameWidth);

	// Java: public TextureFilm( Object tx, int width, int height )
	// Slices the texture into a rows-major grid of frameWidth x frameHeight
	// cells; the id of cell (col, row) is row * cols + col.
	TextureFilm(const spd::Ref<Texture>& texture, int frameWidth, int frameHeight);

	// Java: public TextureFilm( TextureFilm atlas, Object key, int width, int height )
	// Slices the atlas frame `key` into a grid, keeping the atlas dimensions.
	TextureFilm(const TextureFilm& atlas, int key, int frameWidth, int frameHeight);

	// Java: public TextureFilm( int txWidth, int txHeight, int width, int height )
	// Same grid without needing a texture (icon sheets that only know a size).
	TextureFilm(int txWidth, int txHeight, int frameWidth, int frameHeight);

	// Java: public int texWidth / texHeight (private fields, exposed here so a
	// film built without a texture can still be measured).
	int texWidth() const { return texWidth_; }
	int texHeight() const { return texHeight_; }

	// Java: public void add( Object id, RectF rect )
	void add(int id, const utils::RectF& rect);
	// Java: public void add( Object id, float left, float top, float right, float bottom )
	void add(int id, float left, float top, float right, float bottom);

	// Java: add( null, rect ) -- the non-integer key, made explicit.
	void addNull(const utils::RectF& rect) { add(NULL_KEY, rect); }

	// Java: public RectF get( Object id ) -- nullptr is Java's null.
	const utils::RectF* get(int id) const;
	const utils::RectF* getNull() const { return get(NULL_KEY); }

	// Java: public float width( Object id ) / height( Object id )
	float width(int id) const;
	float height(int id) const;

	// Java: public float width( RectF frame ) / height( RectF frame )
	float width(const utils::RectF& frame) const;
	float height(const utils::RectF& frame) const;

private:
	// Shared grid loop of the three slicing constructors. `origin` is the
	// atlas patch's top-left corner in normalised space (0,0 for a full sheet);
	// cols/rows are Java's integer divisions (patch size for an atlas).
	void sliceGrid(int frameWidth, int frameHeight, int cols, int rows,
	               const utils::RectF& origin);

	int texWidth_ = 0;
	int texHeight_ = 0;
	std::map<int, utils::RectF> frames_;
};

}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
