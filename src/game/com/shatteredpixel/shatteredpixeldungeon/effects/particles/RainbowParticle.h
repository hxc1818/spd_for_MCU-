// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.particles
// .RainbowParticle (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/effects/
//   particles/RainbowParticle.java
//
// WHAT THIS IS: a randomly coloured spark for rainbow effects. Each instance
// picks one colour at construction and keeps it for its whole life.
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

class RainbowParticle : public watabou::noosa::particles::PixelParticle {
public:
	// Java: public static final Emitter.Factory BURST (:31-40)
	static watabou::noosa::particles::Emitter::Factory* BURST;

	RainbowParticle();

	// Java: public void reset( float x, float y ) (:50-60)
	void reset(float x, float y);
	// Java: public void resetBurst( float x, float y ) (:62-72)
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
