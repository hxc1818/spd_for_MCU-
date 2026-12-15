// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.particles
// .WindParticle (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/effects/
//   particles/WindParticle.java
//
// WHAT THIS IS: the drifting wind mote. All particles share one slowly
// rotating wind direction; each spawned mote inherits it and then nudges it.
//
// PORT NOTES
//   * Java's `private static float angle` / `private static PointF speed` are
//     class-initialised lazily on first use. C++ inline statics would run at
//     program start and consume Random draws before the game does, so the two
//     values are kept in function-local statics (sharedAngle/sharedSpeed),
//     which preserves Java's first-use timing exactly.
//   * The static field is named `speed` in Java and hides Visual.speed inside
//     the class. The port's accessor is `sharedSpeed()`; the instance field
//     stays Visual::speed.
//   * The nested Wind emitter's `pos` field is `pos_` (C++ cannot have a field
//     and inherited methods with one name).
#pragma once

#include "compat/compat.h"
#include "game/com/watabou/noosa/particles/Emitter.h"
#include "game/com/watabou/noosa/particles/PixelParticle.h"
#include "game/com/watabou/utils/PointF.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {
namespace particles {

class WindParticle : public watabou::noosa::particles::PixelParticle {
public:
	// Java: public static final Emitter.Factory FACTORY (:31-37)
	static watabou::noosa::particles::Emitter::Factory* FACTORY;

	WindParticle();

	// Java: public void reset( float x, float y ) (:50-68)
	void reset(float x, float y);

	void update() override;

	// Java: public static class Wind extends Emitter (:70-89)
	class Wind : public watabou::noosa::particles::Emitter {
	public:
		// Java: public Wind( int pos ) (:74-83)
		explicit Wind(int pos);

		// Java: @Override public void update() (:85-89)
		void update() override;

	private:
		// Java: private int pos; -- renamed, see the header note.
		int pos_ = 0;
	};

private:
	// Java: private static float angle = Random.Float( PointF.PI2 );
	//         private static PointF speed = new PointF().polar( angle, 5 );
	static float& sharedAngle();
	static watabou::utils::PointF& sharedSpeed();
};

}  // namespace particles
}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
