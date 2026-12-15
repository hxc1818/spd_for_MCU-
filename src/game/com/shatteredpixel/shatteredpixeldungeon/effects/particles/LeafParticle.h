// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.particles
// .LeafParticle (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/effects/
//   particles/LeafParticle.java
//
// WHAT THIS IS: a falling leaf. GENERAL picks a fixed green range, while
// LEVEL_SPECIFIC reads the current level's two theme colours
// (Level::color1/color2, the ported Java fields).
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

class LeafParticle
    : public watabou::noosa::particles::PixelParticle::Shrinking {
public:
	// Java: public static int color1; public static int color2; (:29-30) --
	// kept as fields with their Java names; the port's LEVEL_SPECIFIC reads
	// them from Dungeon.level, exactly like the Java code reads the level's.
	inline static int color1 = 0;
	inline static int color2 = 0;

	// Java: public static final Emitter.Factory GENERAL (:33-40)
	static watabou::noosa::particles::Emitter::Factory* GENERAL;
	// Java: public static final Emitter.Factory LEVEL_SPECIFIC (:42-49)
	static watabou::noosa::particles::Emitter::Factory* LEVEL_SPECIFIC;

	LeafParticle();

	// Java: public void reset( float x, float y ) (:57-67)
	void reset(float x, float y);
};

}  // namespace particles
}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
