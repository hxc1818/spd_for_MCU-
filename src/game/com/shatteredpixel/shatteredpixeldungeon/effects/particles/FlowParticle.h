// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.particles
// .FlowParticle (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/effects/
//   particles/FlowParticle.java
//
// WHAT THIS IS: water flowing down from a tile edge. The nested Flow emitter
// is a per-cell pour that only updates while the cell is in the hero's FOV.
//
// NAME DEVIATION: Java's Flow has BOTH a field `pos` and inherited methods
// `pos(...)`; C++ cannot, so the field is `pos_` (same rule as PixelParticle's
// `size_`).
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

class FlowParticle : public watabou::noosa::particles::PixelParticle {
public:
	// Java: public static final Emitter.Factory FACTORY (:32-38)
	static watabou::noosa::particles::Emitter::Factory* FACTORY;

	FlowParticle();

	// Java: public void reset( float x, float y ) (:48-60)
	void reset(float x, float y);

	void update() override;

	// Java: public static class Flow extends Emitter (:67-86)
	class Flow : public watabou::noosa::particles::Emitter {
	public:
		// Java: public Flow( int pos ) (:71-80)
		explicit Flow(int pos);

		// Java: @Override public void update() (:82-85)
		void update() override;

	private:
		// Java: private int pos; -- renamed, see the header note.
		int pos_ = 0;
	};
};

}  // namespace particles
}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
