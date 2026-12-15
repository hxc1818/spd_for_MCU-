// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.particles
// .BlastParticle (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/effects/
//   particles/BlastParticle.java
//
// WHAT THIS IS: the orange blast puff. A shrinking PixelParticle that drifts
// upwards, fades in over its first fifth of life and pops out quickly.
//
// PORT NOTES
//   * Java's `public static final Emitter.Factory FACTORY = new Factory(){...}`
//     becomes a pointer to a singleton factory (Emitter::Factory is abstract,
//     so it cannot be stored by value). The factory recycles a dead
//     BlastParticle child or creates and adds a fresh one, exactly like
//     Java's emitter.recycle( BlastParticle.class ) -- the port's recycle()
//     has no Class filter (see Speck.h's note), which is the same contract
//     for an emitter driven by a single particle type.
//   * PixelParticle's protected `size` field is `size_` in the port
//     (PixelParticle.h), everything else keeps its Java name.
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

class BlastParticle
    : public watabou::noosa::particles::PixelParticle::Shrinking {
public:
	// Java: public static final Emitter.Factory FACTORY (:29-40)
	static watabou::noosa::particles::Emitter::Factory* FACTORY;

	BlastParticle();

	// Java: public void reset( float x, float y ) (:46-56)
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
