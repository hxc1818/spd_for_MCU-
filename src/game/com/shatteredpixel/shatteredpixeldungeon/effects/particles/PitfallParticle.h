// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.particles
// .PitfallParticle (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/effects/
//   particles/PitfallParticle.java
//
// WHAT THIS IS: the black dust kicked up when something falls into a pit.
// FACTORY4 and FACTORY8 differ only in the requested particle size.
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

class PitfallParticle
    : public watabou::noosa::particles::PixelParticle::Shrinking {
public:
	// Java: public static final Emitter.Factory FACTORY4 (:26-32)
	static watabou::noosa::particles::Emitter::Factory* FACTORY4;
	// Java: public static final Emitter.Factory FACTORY8 (:34-40)
	static watabou::noosa::particles::Emitter::Factory* FACTORY8;

	PitfallParticle();

	// Java: public void reset( float x, float y, int size ) (:47-57)
	void reset(float x, float y, int size);
};

}  // namespace particles
}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
