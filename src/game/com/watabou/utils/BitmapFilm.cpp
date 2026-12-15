// SPD C++17 port -- com.watabou.utils.BitmapFilm. See BitmapFilm.h.
#include "game/com/watabou/utils/BitmapFilm.h"

#include <utility>

#include "compat/compat.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace utils {

BitmapFilm::BitmapFilm(std::shared_ptr<noosa::Bitmap> bitmap)
    : bitmap(std::move(bitmap)) {
	// Java would NPE on bitmap.getWidth(); no exceptions, so assert.
	SPD_ASSERT(this->bitmap != nullptr, "BitmapFilm: null bitmap");
	// Java: add( null, new Rect( 0, 0, bitmap.getWidth(), bitmap.getHeight() ) );
	if (this->bitmap != nullptr) {
		addNull(Rect(0, 0, this->bitmap->width(), this->bitmap->height()));
	}
}

BitmapFilm::BitmapFilm(std::shared_ptr<noosa::Bitmap> bitmap, int width)
    // Java: this( bitmap, width, bitmap.getHeight() );
    // Copy the shared_ptr (cheap) so the moved-from parameter is never read.
    : BitmapFilm(bitmap, width, bitmap != nullptr ? bitmap->height() : 0) {}

BitmapFilm::BitmapFilm(std::shared_ptr<noosa::Bitmap> bitmap, int width,
                       int height)
    : bitmap(std::move(bitmap)) {
	// Java would NPE on bitmap.getWidth(), and divide by zero for width or
	// height 0 (ArithmeticException). Exceptions are disabled: assert instead.
	SPD_ASSERT(this->bitmap != nullptr, "BitmapFilm: null bitmap");
	if (this->bitmap == nullptr) {
		return;
	}
	SPD_ASSERT(width > 0 && height > 0,
	           "BitmapFilm: frame size must be positive (Java would divide by zero)");
	if (width <= 0 || height <= 0) {
		return;
	}

	// Java:
	//   int cols = bitmap.getWidth() / width;
	//   int rows = bitmap.getHeight() / height;
	//   for (int i = 0; i < rows; i++)
	//     for (int j = 0; j < cols; j++)
	//       add( i * cols + j, new Rect( j*width, i*height,
	//                                    (j+1)*width, (i+1)*height ) );
	const int cols = this->bitmap->width() / width;
	const int rows = this->bitmap->height() / height;
	for (int i = 0; i < rows; i++) {
		for (int j = 0; j < cols; j++) {
			add(i * cols + j,
			    Rect(j * width, i * height, (j + 1) * width, (i + 1) * height));
		}
	}
}

void BitmapFilm::add(int id, const Rect& rect) {
	// erase+emplace instead of frames[id] = rect: Rect has a user-declared copy
	// constructor, so its implicit copy assignment is deprecated
	// (-Wdeprecated-copy). Same "put" semantics, no assignment.
	frames.erase(id);
	frames.emplace(id, rect);
}

const Rect* BitmapFilm::get(int id) const {
	const auto it = frames.find(id);
	return it == frames.end() ? nullptr : &it->second;
}

}  // namespace utils
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
