// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.particles
// .EarthParticle (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/effects/
//   particles/EarthParticle.java
//
// WHAT THIS IS: the brown dirt chip. Three factories cover the plain, small
// and falling variants; update() fades the size in and out over the life.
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

class EarthParticle : public watabou::noosa::particles::PixelParticle {
public:
	// Java: public static final Emitter.Factory FACTORY (:31-37)
	static watabou::noosa::particles::Emitter::Factory* FACTORY;
	// Java: public static final Emitter.Factory SMALL (:39-45)
	static watabou::noosa::particles::Emitter::Factory* SMALL;
	// Java: public static final Emitter.Factory FALLING (:47-53)
	static watabou::noosa::particles::Emitter::Factory* FALLING;

	EarthParticle();

	// Java: public void reset( float x, float y ) (:60-72)
	void reset(float x, float y);
	// Java: public void resetSmall( float x, float y ) (:74-80)
	void resetSmall(float x, float y);
	// Java: public void resetFalling( float x, float y ) (:82-92)
	void resetFalling(float x, float y);

	void update() override;
};

}  // namespace particles
}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
