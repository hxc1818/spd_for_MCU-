// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.
// GooSprite$GooParticle (SPN v4.0.3)
//
// Faithful port of the nested GooParticle in
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/sprites/
//   GooSprite.java (:171-207)
//
// WHAT THIS IS: the black goo droplet Goo's spray and pump-up emitters pour,
// and the Emitter.Factory that spawns it. It shrinks over its 0.3s lifespan,
// falls under a +50 y acceleration and fades in the second half of its life.
//
// RELOCATION: Java nests it inside sprites.GooSprite (the only user of the
// type is Goo's sprite plus GooWarn/ArcaneBomb's emitters). The Wave 60 brief
// gives it its own effects/GooParticle.{h,cpp} file, so in C++ it is a
// top-level effects::GooParticle; the dotted Java identity stays in this
// comment because the class is not bundlable and is never saved.
#pragma once

#include "game/com/watabou/noosa/particles/Emitter.h"
#include "game/com/watabou/noosa/particles/PixelParticle.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {

class GooParticle
    : public watabou::noosa::particles::PixelParticle::Shrinking {
public:
	// Java: public static final Emitter.Factory FACTORY (:173-178)
	static watabou::noosa::particles::Emitter::Factory* FACTORY;

	// Java: public GooParticle() (:180-187)
	GooParticle();

	// Java: public void reset( float x, float y ) (:189-199)
	void reset(float x, float y);

	// Java: @Override public void update() (:201-206)
	void update() override;
};

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
