// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.particles
// .SmokeParticle (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/effects/
//   particles/SmokeParticle.java
//
// WHAT THIS IS: the dark grey smoke puff. FACTORY rises gently, SPEW is the
// sideways variant a bursting container uses.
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

class SmokeParticle : public watabou::noosa::particles::PixelParticle {
public:
	// Java: public static final Factory FACTORY (:27-33)
	static watabou::noosa::particles::Emitter::Factory* FACTORY;
	// Java: public static final Factory SPEW (:35-41)
	static watabou::noosa::particles::Emitter::Factory* SPEW;

	SmokeParticle();

	// Java: public void reset( float x, float y ) (:49-59)
	void reset(float x, float y);
	// Java: public void resetSpew( float x, float y ) (:61-72)
	void resetSpew(float x, float y);

	void update() override;
};

}  // namespace particles
}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
