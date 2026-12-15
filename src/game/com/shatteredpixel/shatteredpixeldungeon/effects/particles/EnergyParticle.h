// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.particles
// .EnergyParticle (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/effects/
//   particles/EnergyParticle.java
//
// WHAT THIS IS: the pale-yellow motes that converge on an item being
// identified or recharged. The particle is placed so that it reaches the
// spawn point after exactly its lifespan.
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

class EnergyParticle : public watabou::noosa::particles::PixelParticle {
public:
	// Java: public static final Emitter.Factory FACTORY (:27-37)
	static watabou::noosa::particles::Emitter::Factory* FACTORY;

	EnergyParticle();

	// Java: public void reset( float x, float y ) (:47-56)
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
