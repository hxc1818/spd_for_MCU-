// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.CheckedCell
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/effects/
//   CheckedCell.java
//
// WHAT THIS IS: the blue translucent square that sweeps outward from a source
// cell when something is searched, one cell per step of the wave. The delay is
// derived from the true distance between the target and the source, and the
// square shrinks/fades as the wave passes.
//
// NAME DEVIATION: Java has a private field `alpha` AND inherits the method
// `alpha(float)` from Visual. C++ cannot have both, so the field is `alpha_`
// (same rule as PixelParticle's `size_`); the method keeps Java's name.
#pragma once

#include "compat/compat.h"
#include "game/com/watabou/noosa/Image.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {

class CheckedCell : public watabou::noosa::Image {
public:
	// Java: public CheckedCell() (:32-34)
	CheckedCell();

	// Java: public void reset( int pos, int visSource ) (:36-52)
	void reset(int pos, int visSource);

	// Java: @Override public void update() (:54-65)
	void update() override;

private:
	// Java: private float alpha; (:27) -- renamed, see the header note.
	float alpha_ = 0;
	// Java: private float delay; (:28)
	float delay = 0;
};

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
