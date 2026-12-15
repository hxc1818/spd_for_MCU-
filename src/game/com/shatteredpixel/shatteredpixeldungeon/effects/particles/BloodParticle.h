// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.particles
// .BloodParticle (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/effects/
//   particles/BloodParticle.java
//
// WHAT THIS IS: the red blood speck. A shrinking PixelParticle that falls
// under gravity; BURST is the light-mode radial variant used by the blood
// splash. FACTORY and BURST become singleton factory pointers for the same
// reason every particle factory does (see BlastParticle.h).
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

class BloodParticle
    : public watabou::noosa::particles::PixelParticle::Shrinking {
public:
	// Java: public static final Emitter.Factory FACTORY (:29-35)
	static watabou::noosa::particles::Emitter::Factory* FACTORY;
	// Java: public static final Emitter.Factory BURST (:37-45)
	static watabou::noosa::particles::Emitter::Factory* BURST;

	BloodParticle();

	// Java: public void reset( float x, float y ) (:53-64)
	void reset(float x, float y);
	// Java: public void resetBurst( float x, float y ) (:66-76)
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
