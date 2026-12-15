// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.particles
// .PurpleParticle (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/effects/
//   particles/PurpleParticle.java
//
// WHAT THIS IS: the purple magic speck. MISSILE drifts randomly, BURST is the
// light-mode radial variant.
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

class PurpleParticle : public watabou::noosa::particles::PixelParticle {
public:
	// Java: public static final Emitter.Factory MISSILE (:29-35)
	static watabou::noosa::particles::Emitter::Factory* MISSILE;
	// Java: public static final Emitter.Factory BURST (:37-46)
	static watabou::noosa::particles::Emitter::Factory* BURST;

	PurpleParticle();

	// Java: public void reset( float x, float y ) (:53-63)
	void reset(float x, float y);
	// Java: public void resetBurst( float x, float y ) (:65-75)
	void resetBurst(float x, float y);

	void update() override;
};

}  // namespace particles
}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
