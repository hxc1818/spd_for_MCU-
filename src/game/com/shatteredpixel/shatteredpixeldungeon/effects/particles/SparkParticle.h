// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.particles
// .SparkParticle (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/effects/
//   particles/SparkParticle.java
//
// WHAT THIS IS: the electric spark mote. FACTORY arcs upwards, STATIC holds
// still, and resetAttracting aims a mote at a Visual's centre (used by the
// static discharge effect).
#pragma once

#include "compat/compat.h"
#include "game/com/watabou/noosa/Visual.h"
#include "game/com/watabou/noosa/particles/Emitter.h"
#include "game/com/watabou/noosa/particles/PixelParticle.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {
namespace particles {

class SparkParticle : public watabou::noosa::particles::PixelParticle {
public:
	// Java: public static final Emitter.Factory FACTORY (:32-42)
	static watabou::noosa::particles::Emitter::Factory* FACTORY;
	// Java: public static final Emitter.Factory STATIC (:44-54)
	static watabou::noosa::particles::Emitter::Factory* STATIC;

	SparkParticle();

	// Java: public void reset( float x, float y ) (:63-74)
	void reset(float x, float y);
	// Java: public void resetStatic( float x, float y) (:76-84)
	void resetStatic(float x, float y);
	// Java: public void resetAttracting( float x, float y, Visual attracting )
	// (:86-99)
	void resetAttracting(float x, float y,
	                     watabou::noosa::Visual& attracting);

	// Java: public void setMaxSize( float value ) (:101-103)
	void setMaxSize(float value);

	void update() override;
};

}  // namespace particles
}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
