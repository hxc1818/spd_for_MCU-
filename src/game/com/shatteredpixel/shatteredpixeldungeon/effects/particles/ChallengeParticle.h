// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.particles
// .ChallengeParticle (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/effects/
//   particles/ChallengeParticle.java
//
// WHAT THIS IS: the small red fleck that rises from a challenge shrine.
// A shrinking PixelParticle whose alpha follows the remaining life.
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

class ChallengeParticle
    : public watabou::noosa::particles::PixelParticle::Shrinking {
public:
	// Java: public static final Emitter.Factory FACTORY (:28-38)
	static watabou::noosa::particles::Emitter::Factory* FACTORY;

	ChallengeParticle();

	// Java: public void reset( float x, float y ) (:47-58)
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
