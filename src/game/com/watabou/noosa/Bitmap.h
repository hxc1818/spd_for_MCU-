// SPD C++17 port -- software bitmap backing the noosa Texture/Image pair.
//
// In SPD, Texture is a GL texture wrapping a Bitmap (libGDX Pixmap) and Image
// draws a UV sub-rectangle of it. The PC port has no GL: textures are plain
// ARGB32 pixel buffers in main memory and Image draws them with the software
// rasteriser (Renderer). Keeping a real Bitmap means the same data can be
// generated procedurally today and decoded from PNG later without changing
// Image.
//
// Pixels are 0xAARRGGBB, matching the Java int colours SPD is full of.
//
// Bounds behaviour: Java would throw ArrayIndexOutOfBounds on a bad access.
// The port has exceptions disabled, so get() returns 0 and set() is ignored
// for out-of-range coordinates. The rasteriser relies on that for sprites that
// hang off the edge of a texture; a genuinely wrong coordinate is still caught
// by the tests that pin real rectangles.
#pragma once

#include <cstdint>
#include <vector>

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {

class Bitmap {
public:
	Bitmap() = default;
	Bitmap(int width, int height);
	Bitmap(int width, int height, uint32_t fill);

	int width() const { return width_; }
	int height() const { return height_; }
	bool isEmpty() const { return width_ <= 0 || height_ <= 0; }

	uint32_t get(int x, int y) const;
	void set(int x, int y, uint32_t color);

	void fill(uint32_t color);
	void fillRect(int x, int y, int w, int h, uint32_t color);
	void clear() { fill(0); }

	// Source-over copy at (dx, dy). Fully transparent source pixels are
	// skipped, so blitting onto a transparent bitmap keeps its holes.
	void blit(const Bitmap& src, int dx, int dy);
	void blitRegion(const Bitmap& src, int sx, int sy, int w, int h,
	                int dx, int dy);

	// Copied region. Out-of-range reads come back transparent (0).
	Bitmap sub(int x, int y, int w, int h) const;

	const uint32_t* data() const { return pixels_.data(); }
	uint32_t* data() { return pixels_.data(); }

private:
	int width_ = 0;
	int height_ = 0;
	std::vector<uint32_t> pixels_;
};

}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
