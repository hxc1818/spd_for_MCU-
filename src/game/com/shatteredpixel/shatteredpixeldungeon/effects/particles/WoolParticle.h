// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.particles
// .WoolParticle (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/effects/
//   particles/WoolParticle.java
//
// WHAT THIS IS: the fluffy wool tuft that floats up off sheep/wool gear.
#pragma once

#include "compat/compat.h"
#include "game/com/watabou/noosa/particles/Emitter.h"
#include "game/com/watabou/noosa/particles/PixelParticle.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {
namespace particles {

class WoolParticle
    : public watabou::noosa::particles::PixelParticle::Shrinking {
public:
	// Java: public static final Emitter.Factory FACTORY (:27-33)
	static watabou::noosa::particles::Emitter::Factory* FACTORY;

	WoolParticle();

	// Java: public void reset( float x, float y ) (:42-53)
	void reset(float x, float y);
};

}  // namespace particles
}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
