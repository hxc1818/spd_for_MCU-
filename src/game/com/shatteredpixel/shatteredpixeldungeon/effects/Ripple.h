// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.Ripple
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/effects/
//   Ripple.java
//
// WHAT THIS IS: the expanding water ripple drawn on a flooded tile. It is an
// Image over the RIPPLE frame of the effects sheet that grows from zero to
// full size while fading out over half a second.
//
// ASSET SEAM: the effects sheet comes from Effects::setTexture (see
// Effects.h); the constructor keeps Java's no-argument signature.
#pragma once

#include "compat/compat.h"
#include "game/com/watabou/noosa/Image.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {

class Ripple : public watabou::noosa::Image {
public:
	// Java: public Ripple() (:31-33)
	Ripple();

	// Java: public void reset( int p ) (:35-50)
	void reset(int p);

	// Java: @Override public void update() (:52-65)
	void update() override;

private:
	// Port-only: re-copy Java's constructor state (effects sheet and frame)
	// when a recycled instance is reset. The sheet is late-loading, so a
	// Ripple built before the asset install must not keep sampling the old
	// (or null) texture forever.
	void refreshTexture();

	// Java: private static final float TIME_TO_FADE = 0.5f; (:27)
	static constexpr float TIME_TO_FADE = 0.5f;

	// Java: private float time; (:29)
	float time = 0;
};

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
