// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.particles
// .ShaftParticle (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/effects/
//   particles/ShaftParticle.java
//
// WHAT THIS IS: the light shaft beam drawn inside a level's stairs shaft. A
// tall thin quad that rises and fades.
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

class ShaftParticle : public watabou::noosa::particles::PixelParticle {
public:
	// Java: public static final Emitter.Factory FACTORY (:27-37)
	static watabou::noosa::particles::Emitter::Factory* FACTORY;

	ShaftParticle();

	// Java: public void reset( float x, float y ) (:43-52)
	void reset(float x, float y);

	void update() override;

private:
	// Java: private float offs; (:41)
	float offs = 0;
};

}  // namespace particles
}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
