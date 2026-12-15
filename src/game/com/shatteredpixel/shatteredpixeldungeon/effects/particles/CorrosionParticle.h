// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.particles
// .CorrosionParticle (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/effects/
//   particles/CorrosionParticle.java
//
// WHAT THIS IS: the corrosive gas speck. MISSILE drifts slowly backwards,
// SPLASH sprays outward; both fade from grey to orange as they grow.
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

class CorrosionParticle : public watabou::noosa::particles::PixelParticle {
public:
	// Java: public static final Emitter.Factory MISSILE (:31-40)
	static watabou::noosa::particles::Emitter::Factory* MISSILE;
	// Java: public static final Emitter.Factory SPLASH (:42-51)
	static watabou::noosa::particles::Emitter::Factory* SPLASH;

	CorrosionParticle();

	// Java: public void resetMissile( float x, float y ) (:60-70)
	void resetMissile(float x, float y);
	// Java: public void resetSplash( float x, float y ) (:72-82)
	void resetSplash(float x, float y);

	void update() override;
};

}  // namespace particles
}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
