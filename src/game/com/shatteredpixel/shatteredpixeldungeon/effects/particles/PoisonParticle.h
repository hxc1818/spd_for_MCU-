// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.particles
// .PoisonParticle (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/effects/
//   particles/PoisonParticle.java
//
// WHAT THIS IS: the poisonous gas speck. MISSILE drifts backwards, SPLASH
// sprays outward; both shift from purple to green as they fade.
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

class PoisonParticle : public watabou::noosa::particles::PixelParticle {
public:
	// Java: public static final Emitter.Factory MISSILE (:31-41)
	static watabou::noosa::particles::Emitter::Factory* MISSILE;
	// Java: public static final Emitter.Factory SPLASH (:43-53)
	static watabou::noosa::particles::Emitter::Factory* SPLASH;

	PoisonParticle();

	// Java: public void resetMissile( float x, float y ) (:62-72)
	void resetMissile(float x, float y);
	// Java: public void resetSplash( float x, float y ) (:74-84)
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
