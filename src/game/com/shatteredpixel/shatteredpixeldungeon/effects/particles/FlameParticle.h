// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.particles
// .FlameParticle (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/effects/
//   particles/FlameParticle.java
//
// WHAT THIS IS: the ordinary orange flame mote used by burning effects.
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

class FlameParticle
    : public watabou::noosa::particles::PixelParticle::Shrinking {
public:
	// Java: public static final Emitter.Factory FACTORY (:27-37)
	static watabou::noosa::particles::Emitter::Factory* FACTORY;

	FlameParticle();

	// Java: public void reset( float x, float y ) (:46-56)
	void reset(float x, float y);

	void update() override;
};

}  // namespace particles
}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
