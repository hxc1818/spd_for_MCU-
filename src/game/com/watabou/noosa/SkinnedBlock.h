// SPD C++17 port -- com.watabou.noosa.SkinnedBlock (SPN v4.0.3)
//
// Faithful port of
//   shattered-pixel-dungeon/SPD-classes/src/main/java/com/watabou/noosa/SkinnedBlock.java
//
// A tiled background: the texture is sampled with REPEAT and the visible UV
// window is moved by offset()/offsetTo() instead of moving the quad. The
// software renderer has no GL wrap mode, so the UV window is kept in
// Image::frame_ exactly like the Java vertices: values outside [0,1] are
// passed through to the rasteriser, which clamps each sample (the same visual
// result as REPEAT only inside the texture; a wrap-aware sampler is a
// documented renderer limitation, not a second implementation here).
//
// NAME DEVIATIONS (C++ cannot have a data member and a method with one name):
//   Java field `scale` (inherited Visual PointF) vs method scale(float,float)
//     -> the method is `scaleUV()`.
//   Image::updateFrame() is private and non-virtual in the port, so
//   SkinnedBlock's override is a same-named private method that only its own
//   methods call. Image::frame() (also non-virtual here) is hidden, not
//   overridden, for the same reason; Java's dynamic dispatch is restored by
//   SkinnedBlock's own frame()/size()/offset*() entry points.

#pragma once

#include "compat/compat.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/utils/RectF.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {

class SkinnedBlock : public Image {
public:
	// Java: public SkinnedBlock( float width, float height, Object tx )
	SkinnedBlock(float width, float height, const spd::Ref<Texture>& tx);

	// Java: public boolean autoAdjust = false;
	bool autoAdjust = false;

	// Java: @Override public void frame( RectF frame )
	// Hides Image::frame (non-virtual here); the inherited overloads are
	// still wanted, exactly like Java's overload set.
	using Image::frame;
	void frame(const utils::RectF& frameValue);

	// Java: public void offsetTo( float x, float y )
	void offsetTo(float x, float y);
	// Java: public void offset( float x, float y )
	void offset(float x, float y);

	// Java: public float offsetX() / offsetY()
	float offsetX() const { return offsetX_; }
	float offsetY() const { return offsetY_; }

	// Java: public void scale( float x, float y ) -- renamed, see above.
	void scaleUV(float x, float y);

	// Java: public void size( float w, float h )
	void size(float w, float h);

private:
	// Java: @Override protected void updateFrame()
	void updateFrame();

	// Java: protected float scaleX, scaleY, offsetX, offsetY;
	float scaleX_ = 1.0f;
	float scaleY_ = 1.0f;
	float offsetX_ = 0.0f;
	float offsetY_ = 0.0f;
};

}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
