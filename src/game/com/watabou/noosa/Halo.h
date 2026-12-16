// SPD C++17 port -- com.watabou.noosa.Halo (SPN v4.0.3)
//
// Faithful port of
//   shattered-pixel-dungeon/SPD-classes/src/main/java/com/watabou/noosa/Halo.java
//
// A soft radial white glow. Java builds the texture once (cached by class key)
// by filling 64 concentric circles of alpha 0x08 into a 257x257 Pixmap, then
// draws it as a normal Image. The port builds the same bitmap procedurally into
// a Bitmap/Texture pair; TextureCache does not exist here, so the cache is a
// function-local static keyed by nothing (there is only one halo texture).
//
// NAME NOTE: Java has the field `brightness` AND the inherited method
// brightness(float) from Visual. C++ cannot have both, so the field is
// `brightness_`; the method keeps its name.

#pragma once

#include "compat/compat.h"
#include "game/com/watabou/noosa/Image.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {

class Halo : public Image {
public:
	// Java: protected static final int RADIUS = 128;
	static constexpr int RADIUS = 128;

	// Java: public Halo()
	Halo();

	// Java: public Halo( float radius, int color, float brightness )
	Halo(float radiusValue, int color, float brightnessValue);

	// Java: public Halo point( float x, float y ) -- covariant return.
	// C++ hides the inherited overloads, so bring them back (Java overloads
	// include the base methods).
	using Image::point;
	Halo& point(float px, float py);

	// Java: @Override public void alpha( float value )
	// Hides Visual::alpha (not virtual in the port) and keeps the Java
	// brightness bookkeeping. Bring the inherited getter back into scope.
	using Visual::alpha;
	void alpha(float value);

	// Java: public void radius( float value )
	void radius(float value);

	// Java field `radius` (protected).
	float radiusValue() const { return radius_; }

	// Java field `brightness` (protected), renamed. The getter does not use
	// Java's field name because Visual::brightness(float) must stay callable.
	using Visual::brightness;
	float haloBrightness() const { return brightness_; }

protected:
	float radius_ = static_cast<float>(RADIUS);
	float brightness_ = 1.0f;
};

}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
