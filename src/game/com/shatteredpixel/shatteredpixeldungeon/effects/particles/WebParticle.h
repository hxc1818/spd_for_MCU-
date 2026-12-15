// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.particles
// .WebParticle (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/effects/
//   particles/WebParticle.java
//
// WHAT THIS IS: one strand of a spider web. The factory spawns three strands
// per call, each with a random rotation.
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

class WebParticle : public watabou::noosa::particles::PixelParticle {
public:
	// Java: public static final Emitter.Factory FACTORY (:27-36)
	static watabou::noosa::particles::Emitter::Factory* FACTORY;

	WebParticle();

	// Java: public void reset( float x, float y ) (:45-55)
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
