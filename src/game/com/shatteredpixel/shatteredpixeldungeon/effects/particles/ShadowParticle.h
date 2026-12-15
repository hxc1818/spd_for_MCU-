// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.particles
// .ShadowParticle (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/effects/
//   particles/ShadowParticle.java
//
// WHAT THIS IS: the dark purple shadow wisp. MISSILE drifts, CURSE converges
// on the spawn point, UP rises with gravity.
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

class ShadowParticle
    : public watabou::noosa::particles::PixelParticle::Shrinking {
public:
	// Java: public static final Emitter.Factory MISSILE (:29-35)
	static watabou::noosa::particles::Emitter::Factory* MISSILE;
	// Java: public static final Emitter.Factory CURSE (:37-43)
	static watabou::noosa::particles::Emitter::Factory* CURSE;
	// Java: public static final Emitter.Factory UP (:45-51)
	static watabou::noosa::particles::Emitter::Factory* UP;

	ShadowParticle();

	// Java: public void reset( float x, float y ) (:53-63)
	void reset(float x, float y);
	// Java: public void resetCurse( float x, float y ) (:65-76)
	void resetCurse(float x, float y);
	// Java: public void resetUp( float x, float y ) (:78-89)
	void resetUp(float x, float y);

	void update() override;
};

}  // namespace particles
}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
