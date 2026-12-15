// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.Identification
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/effects/
//   Identification.java
//
// WHAT THIS IS: the blue sparkle burst shown when an item is identified. The
// dot matrix defines a question-mark-ish shape; each dot gets two Specks that
// fly out to it, decelerating, and the group kills itself once all are dead.
//
// BLENDING: Java's draw() switches to additive light mode. The software
// renderer has no blend modes (Renderer.h), so draw() is Group::draw() and the
// switch is a documented no-op -- same decision as Emitter::draw.
#pragma once

#include "compat/compat.h"
#include "game/com/watabou/noosa/Group.h"
#include "game/com/watabou/noosa/particles/PixelParticle.h"
#include "game/com/watabou/utils/PointF.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {

class Identification : public watabou::noosa::Group {
public:
	// Java: public Identification( PointF p ) (:50-57)
	explicit Identification(watabou::utils::PointF p);

	// Java: @Override public void update() (:59-65)
	void update() override;

	// Java: @Override public void draw() (:67-72)
	void draw() override;

	// Java: public static class Speck extends PixelParticle (:74-120)
	class Speck : public watabou::noosa::particles::PixelParticle {
	public:
		// Java: public Speck( float x0, float y0, int mx, int my ) (:81-105)
		Speck(float x0, float y0, int mx, int my);

		// Java: @Override public void update() (:107-116)
		void update() override;

	private:
		// Java: private static final int COLOR = 0x4488CC; (:76)
		static constexpr int COLOR = 0x4488CC;
		// Java: private static final int SIZE = 3; (:77)
		static constexpr int SIZE = 3;
	};

private:
	// Java: private static int[] DOTS = {...}; (:29-40)
	inline static constexpr int DOTS[] = {
	    -1, -3, 0, -3, +1, -3, -1, -2, +1, -2,
	    +1, -1, 0, 0,  +1, 0,  0,  +1, 0,  +3};
};

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
