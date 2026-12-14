// SPD C++17 port -- software bitmap. See Bitmap.h.
#include "game/com/watabou/noosa/Bitmap.h"

#include <algorithm>

#include "game/com/watabou/noosa/Color.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {

Bitmap::Bitmap(int width, int height)
    : width_(width > 0 ? width : 0),
      height_(height > 0 ? height : 0),
      pixels_(static_cast<size_t>(width_) * static_cast<size_t>(height_), 0) {}

Bitmap::Bitmap(int width, int height, uint32_t fillColor)
    : Bitmap(width, height) {
	fill(fillColor);
}

uint32_t Bitmap::get(int x, int y) const {
	if (x < 0 || y < 0 || x >= width_ || y >= height_) return 0;
	return pixels_[static_cast<size_t>(y) * static_cast<size_t>(width_) +
	               static_cast<size_t>(x)];
}

void Bitmap::set(int x, int y, uint32_t color) {
	if (x < 0 || y < 0 || x >= width_ || y >= height_) return;
	pixels_[static_cast<size_t>(y) * static_cast<size_t>(width_) +
	        static_cast<size_t>(x)] = color;
}

void Bitmap::fill(uint32_t color) {
	std::fill(pixels_.begin(), pixels_.end(), color);
}

void Bitmap::fillRect(int x, int y, int w, int h, uint32_t color) {
	const int x0 = std::max(0, x);
	const int y0 = std::max(0, y);
	const int x1 = std::min(width_, x + w);
	const int y1 = std::min(height_, y + h);
	for (int yy = y0; yy < y1; ++yy) {
		for (int xx = x0; xx < x1; ++xx) {
			set(xx, yy, color);
		}
	}
}

void Bitmap::blit(const Bitmap& src, int dx, int dy) {
	blitRegion(src, 0, 0, src.width(), src.height(), dx, dy);
}

void Bitmap::blitRegion(const Bitmap& src, int sx, int sy, int w, int h,
                        int dx, int dy) {
	for (int yy = 0; yy < h; ++yy) {
		for (int xx = 0; xx < w; ++xx) {
			const uint32_t s = src.get(sx + xx, sy + yy);
			if (Color::alpha(s) == 0) continue;
			const int tx = dx + xx;
			const int ty = dy + yy;
			set(tx, ty, Color::blend(s, get(tx, ty)));
		}
	}
}

Bitmap Bitmap::sub(int x, int y, int w, int h) const {
	Bitmap out(w, h);
	for (int yy = 0; yy < h; ++yy) {
		for (int xx = 0; xx < w; ++xx) {
			out.set(xx, yy, get(x + xx, y + yy));
		}
	}
	return out;
}

}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
