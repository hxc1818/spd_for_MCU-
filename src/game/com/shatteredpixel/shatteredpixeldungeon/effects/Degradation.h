// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.Degradation
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/effects/
//   Degradation.java
//
// WHAT THIS IS: the rusty-orange crumble burst shown when equipment degrades.
// Four shape matrices (weapon/armor/ring/wand) describe where the specks fly;
// the group kills itself once every speck is dead.
//
// PORT NOTE: the Java factories return the constructed Degradation. Gizmos are
// Ref-owned in the port (Group holds spd::Ref<Gizmo>), so the factories return
// spd::Ref<Degradation>; the caller adds it to a group exactly like Java.
//
// BLENDING: Java's draw() switches to additive light mode; the software
// Renderer carries the same two blend functions (Renderer::BlendMode), so the
// switch is honoured exactly like Java.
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

class Degradation : public watabou::noosa::Group {
public:
	// Java: public static Degradation weapon( PointF p ) (:67-69)
	static spd::Ref<Degradation> weapon(watabou::utils::PointF p);
	// Java: public static Degradation armor( PointF p ) (:71-73)
	static spd::Ref<Degradation> armor(watabou::utils::PointF p);
	// Java: public static Degradation ring( PointF p ) (:75-77)
	static spd::Ref<Degradation> ring(watabou::utils::PointF p);
	// Java: public static Degradation wand( PointF p ) (:79-81)
	static spd::Ref<Degradation> wand(watabou::utils::PointF p);

	// Java: @Override public void update() (:91-97)
	void update() override;

	// Java: @Override public void draw() (:99-104)
	void draw() override;

	// Java: public static class Speck extends PixelParticle (:106-147)
	class Speck : public watabou::noosa::particles::PixelParticle {
	public:
		// Java: public Speck( float x0, float y0, int mx, int my ) (:113-137)
		Speck(float x0, float y0, int mx, int my);

		// Java: @Override public void update() (:139-146)
		void update() override;

	private:
		// Java: private static final int COLOR = 0xFF4422; (:108)
		static constexpr int COLOR = 0xFF4422;
		// Java: private static final int SIZE = 3; (:109)
		static constexpr int SIZE = 3;
	};

private:
	// Java: private Degradation( PointF p, int[] matrix ) (:83-89)
	Degradation(watabou::utils::PointF p, const int* matrix, int length);

	// Java: private static int[] WEAPON/ARMOR/RING/WAND (:29-65)
	inline static constexpr int WEAPON[] = {+2, -2, +1, -1, 0, 0, -1, +1,
	                                       -2, +2, -2, 0,  0, +2};
	inline static constexpr int ARMOR[] = {
	    -2, -1, -1, -1, +1, -1, +2, -1, -2, 0,  -1, 0,  0,  0,
	    +1, 0,  +2, 0,  -1, +1, +1, +1, -1, +2, 0,  +2, +1, +2};
	inline static constexpr int RING[] = {0, -1, -1, 0, 0, 0,  +1, 0, -1,
	                                     +1, +1, -1, +2, 0, +2, +1, +2};
	inline static constexpr int WAND[] = {+2, -2, +1, -1, 0, 0, -1, +1,
	                                     -2, +2, +1, -2, +2, -1};
};

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
