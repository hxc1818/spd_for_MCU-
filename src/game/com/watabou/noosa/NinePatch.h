// SPD C++17 port -- com.watabou.noosa.NinePatch (SPN v4.0.3)
//
// Faithful port of
//   shattered-pixel-dungeon/SPD-classes/src/main/java/com/watabou/noosa/NinePatch.java
//
// A NinePatch stretches one texture as 3x3 slices: the four corners keep their
// size, the four edges stretch along one axis and the centre stretches both.
//
// The GL build bakes the 9 quads into a vertex buffer. The software renderer
// takes one textured quad at a time, so the same 9 slices are kept as plain
// geometry (destination rect + source UV rect) and emitted one by one in
// draw(). The slice data is rebuilt by updateSlices() exactly where Java calls
// updateVertices(): construction, size() and a flip change.
//
// NAME DEVIATIONS (C++ cannot have a field and a method with one name):
//   Java field `marginLeft`  -> private `marginLeft_`  (getter keeps the name)
//   Java field `flipHorizontal` -> private `flipHorizontal_`
//   Java field `texture`     -> private `texture_`      (getter `texture()`)
//
// Flip semantics: Java mirrors the whole patch by swapping the source UVs of
// the opposite slices and reversing each slice's UVs. The software rasteriser
// only samples an ascending source rect, so the slice source regions are
// swapped here and the per-quad flip flags do the reversal -- same pixels.
#pragma once

#include "compat/compat.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/noosa/Visual.h"
#include "game/com/watabou/utils/RectF.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {

class NinePatch : public Visual {
public:
	NinePatch(spd::Ref<Texture> tx, int margin);

	NinePatch(spd::Ref<Texture> tx, int mLeft, int mTop, int mRight, int mBottom);

	NinePatch(spd::Ref<Texture> tx, int rx, int ry, int rw, int rh, int margin);

	NinePatch(spd::Ref<Texture> tx, int rx, int ry, int rw, int rh,
	          int mLeft, int mTop, int mRight, int mBottom);

	int marginLeft() const { return marginLeft_; }
	int marginRight() const { return marginRight_; }
	int marginTop() const { return marginTop_; }
	int marginBottom() const { return marginBottom_; }

	int marginHor() const { return marginLeft_ + marginRight_; }
	int marginVer() const { return marginTop_ + marginBottom_; }

	float innerWidth() const;
	float innerHeight() const;
	float innerRight() const;
	float innerBottom() const;

	void flipHorizontal(bool value);
	bool flipHorizontal() const { return flipHorizontal_; }

	void flipVertical(bool value);
	bool flipVertical() const { return flipVertical_; }

	void size(float w, float h);

	spd::Ref<Texture> texture() const { return texture_; }

	// Port-only: the outer source rect in normalised UV space (Java's
	// protected `outterF` field, see updateVertices()). Exposed so tests that
	// pin an atlas slice can check the exact source region a patch samples;
	// game code never needs it.
	const utils::RectF& sourceRect() const { return outterF_; }

	void draw() override;
	void destroy() override;

private:
	// One emitted quad: destination rect in patch-local space and the source
	// rect in normalised UV space.
	struct Slice {
		float dx = 0;
		float dy = 0;
		float dw = 0;
		float dh = 0;
		float u0 = 0;
		float v0 = 0;
		float u1 = 0;
		float v1 = 0;
	};

	void updateSlices();

	spd::Ref<Texture> texture_;
	utils::RectF outterF_;
	utils::RectF innerF_;

	int marginLeft_ = 0;
	int marginRight_ = 0;
	int marginTop_ = 0;
	int marginBottom_ = 0;

	bool flipHorizontal_ = false;
	bool flipVertical_ = false;

	Slice slices_[9];
};

}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
