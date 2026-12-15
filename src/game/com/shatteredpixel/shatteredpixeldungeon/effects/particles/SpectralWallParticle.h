// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.particles
// .SpectralWallParticle (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/effects/
//   particles/SpectralWallParticle.java
//
// WHAT THIS IS: the ghostly brick highlight drawn on walls. The region style
// is chosen from Dungeon.depth (sewers .. demon halls), each with its own
// palette and brick grid.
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

class SpectralWallParticle
    : public watabou::noosa::particles::PixelParticle {
public:
	// Java: public static final Emitter.Factory FACTORY (:30-57)
	static watabou::noosa::particles::Emitter::Factory* FACTORY;

	SpectralWallParticle();

	// Java: public void reset( float x, float y ) (:68-117)
	void reset(float x, float y);

	// Java: public void update() (:119-123) -- Java omits @Override here.
	void update() override;

private:
	// Java: private int type = 0; (:59) -- 1-5 for sewers .. demon halls.
	int type = 0;
	// Java: private float xScale = 0, yScale = 0; (:60)
	float xScale = 0;
	float yScale = 0;
};

}  // namespace particles
}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
