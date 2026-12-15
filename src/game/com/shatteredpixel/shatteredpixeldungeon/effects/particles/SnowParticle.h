// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.particles
// .SnowParticle (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/effects/
//   particles/SnowParticle.java
//
// WHAT THIS IS: a slow white snowflake falling at a fixed speed.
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

class SnowParticle : public watabou::noosa::particles::PixelParticle {
public:
	// Java: public static final Emitter.Factory FACTORY (:27-33)
	static watabou::noosa::particles::Emitter::Factory* FACTORY;

	SnowParticle();

	// Java: public void reset( float x, float y ) (:41-48)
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
