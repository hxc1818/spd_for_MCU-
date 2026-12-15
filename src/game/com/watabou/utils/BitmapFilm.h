// SPD C++17 port -- com.watabou.utils.BitmapFilm (SPN v4.0.3)
//
// Faithful port of
//   SPD-classes/src/main/java/com/watabou/utils/BitmapFilm.java
//
// WHAT THIS IS: a lookup table from an id to an integer Rect inside a Bitmap.
// A sprite sheet is sliced into a rows-major grid (the id of cell (col, row) is
// row * cols + col), or a single full-bitmap frame is stored under the null key.
//
// PORT NOTES
//   * libGDX's Pixmap is replaced by noosa::Bitmap (software ARGB32 buffer,
//     pixels 0xAARRGGBB). BitmapFilm only reads width/height, so the pair maps
//     one-to-one.
//   * Java keys the HashMap by Object. Every call site uses an Integer id plus
//     the `null` key the single-argument constructor installs; the port keeps
//     std::map<int, Rect> and spells null as NULL_KEY (INT32_MIN), the same
//     convention as TextureFilm. addNull()/getNull() are the readable aliases.
//   * MISSING IDS: Java's get() returns null; the port returns nullptr, so
//     callers keep the same null check.
//   * Java would NPE on a null bitmap or throw on a zero frame size. With
//     exceptions disabled the port asserts instead (see the .cpp).
#pragma once

#include <cstdint>
#include <map>
#include <memory>

#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/utils/Rect.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace utils {

class BitmapFilm {
public:
	// Java: the `null` key used by BitmapFilm( Pixmap ) for the full frame.
	static constexpr int NULL_KEY = INT32_MIN;

	// Java: public BitmapFilm( Pixmap bitmap )
	// Installs null -> Rect( 0, 0, bitmap.getWidth(), bitmap.getHeight() ).
	explicit BitmapFilm(std::shared_ptr<noosa::Bitmap> bitmap);

	// Java: public BitmapFilm( Pixmap bitmap, int width )
	// Delegates to ( bitmap, width, bitmap.getHeight() ).
	BitmapFilm(std::shared_ptr<noosa::Bitmap> bitmap, int width);

	// Java: public BitmapFilm( Pixmap bitmap, int width, int height )
	// Slices the bitmap into a rows-major grid of width x height cells; the id
	// of cell (col, row) is row * cols + col.
	BitmapFilm(std::shared_ptr<noosa::Bitmap> bitmap, int width, int height);

	// Java: public void add( Object id, Rect rect )
	void add(int id, const Rect& rect);

	// Java: add( null, rect ) -- the non-integer key, made explicit.
	void addNull(const Rect& rect) { add(NULL_KEY, rect); }

	// Java: public Rect get( Object id ) -- nullptr is Java's null.
	const Rect* get(int id) const;
	const Rect* getNull() const { return get(NULL_KEY); }

	// Java: public Pixmap bitmap;
	std::shared_ptr<noosa::Bitmap> bitmap;

protected:
	// Java: protected HashMap<Object,Rect> frames = new HashMap<>();
	std::map<int, Rect> frames;
};

}  // namespace utils
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
