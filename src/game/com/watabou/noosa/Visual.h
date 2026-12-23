// SPD C++17 port -- com.watabou.noosa.Visual (SPN v4.0.3)
//
// Faithful port of
//   shattered-pixel-dungeon/SPD-classes/src/main/java/com/watabou/noosa/Visual.java
//
// Visual is the drawable base: position, size, origin, scale, rotation, the
// motion integration (speed/acc) and the eight lighting floats that the noosa
// shader applies to the texture. The software renderer (Renderer) consumes
// exactly those values, so tint()/brightness()/invert() keep the same meaning
// they have in GL.
//
// The 16-float GL matrix becomes Transform2D (2D affine). The Java code caches
// the last x/y/width/height/angle/scale/origin and only rebuilds the matrix
// when one changed; the same cache is kept because it is observable through
// the protected matrix in subclasses that draw mid-update.
#pragma once

#include <cstdint>

#include "game/com/watabou/noosa/Gizmo.h"
#include "game/com/watabou/noosa/Transform2D.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/watabou/utils/PointF.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {

// The eight shader uniforms, grouped so the rasteriser takes one argument
// instead of eight. Field order matches the uLighting(...) call in Image.draw.
struct Lighting {
	float rm = 1, gm = 1, bm = 1, am = 1;
	float ra = 0, ga = 0, ba = 0, aa = 0;
};

class Visual : public Gizmo {
public:
	Visual(float x, float y, float width, float height);

	float x = 0;
	float y = 0;
	float width = 0;
	float height = 0;

	utils::PointF scale{1, 1};
	utils::PointF origin{0, 0};

	float rm = 1, gm = 1, bm = 1, am = 1;
	float ra = 0, ga = 0, ba = 0, aa = 0;

	utils::PointF speed{0, 0};
	utils::PointF acc{0, 0};

	float angle = 0;
	float angularSpeed = 0;

	void update() override;
	void draw() override;

	utils::PointF point() const { return utils::PointF(x, y); }
	utils::PointF& point(utils::PointF& p);
	utils::Point& point(utils::Point& p);

	utils::PointF center() const;
	utils::PointF& center(utils::PointF& p);
	// Java: public PointF center( Visual v ) -- where to place v so it is
	// centred on this visual.
	utils::PointF center(const Visual& v) const;

	void originToCenter();

	// Java: public float width() { return width * scale.x; }
	float widthScaled() const { return width * scale.x; }
	float heightScaled() const { return height * scale.y; }

	void alpha(float value);
	float alpha() const { return am + aa; }

	void invert();
	void lightness(float value);
	void brightness(float value);

	void tint(float r, float g, float b, float strength);
	void tint(int color, float strength);
	// color must include an alpha component (e.g. 0x80FF0000).
	void tint(int color);

	void color(float r, float g, float b);
	void color(int color);

	void hardlight(float r, float g, float b);
	void hardlight(int color);

	void resetColor();

	bool overlapsPoint(float x, float y) const;
	bool overlapsScreenPoint(int x, int y) const;

	bool isVisible() override;

	// Port-only no-RTTI tag for Java's `vis instanceof BitmapText`
	// (ActionIndicator.layout uses BitmapText.baseLine()). BitmapText
	// overrides it; every other Visual keeps false.
	virtual bool isBitmapText() const { return false; }

	// The eight shader uniforms exactly as NoosaScript.lighting() would push
	// them: rm/gm/bm already scaled by NoosaScript::brightnessMulti, the rest
	// unchanged. Consumed by Renderer's quad and triangle paths.
	Lighting lighting() const;

protected:
	void updateMotion();
	// Virtual so subclasses can post-process the matrix (SurfaceScene's
	// GrassPatch reproduces Java's Matrix.skewX override).
	virtual void updateMatrix();

	// The cached model matrix, equivalent to Java's Visual.matrix (2D part).
	Transform2D matrix_;

private:
	float lastX_ = 0, lastY_ = 0, lastW_ = 0, lastH_ = 0, lastA_ = 0;
	utils::PointF lastScale_{0, 0};
	utils::PointF lastOrigin_{0, 0};
	bool matrixValid_ = false;
};

}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
