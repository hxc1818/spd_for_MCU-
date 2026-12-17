// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.Lightning
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/effects/
//   Lightning.java
//
// WHAT THIS IS: a short-lived electric arc between two points, built from one
// or more Arc groups (each Arc is two jagged Image segments). The whole group
// fades over DURATION and then fires a callback.
//
// PORT NOTES
//   * The Java `List<Arc> arcs` becomes std::vector<spd::Ref<Arc>>; every arc
//     is also added to the group exactly like Java.
//   * Callback is held as spd::Ref<Callback> (Callback.h ownership).
//   * BLENDING: Java's draw() switches to additive light mode. The software
//     Renderer carries the same two blend functions (Renderer::BlendMode), so
//     the switch is honoured exactly like Java.
#pragma once

#include "compat/compat.h"
#include "game/com/watabou/noosa/Group.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/utils/Callback.h"
#include "game/com/watabou/utils/PointF.h"

#include <vector>

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {

class Effects;

class Lightning : public watabou::noosa::Group {
public:
	// Forward declaration so the List constructor below names the nested Arc
	// (the full definition follows at the end of the class, like Java's).
	class Arc;

	// Java: public Lightning(int from, int to, Callback callback) (:37-39)
	Lightning(int from, int to, const spd::Ref<watabou::utils::Callback>& callback);
	// Java: public Lightning(PointF from, int to, Callback callback) (:41-43)
	Lightning(watabou::utils::PointF from, int to,
	          const spd::Ref<watabou::utils::Callback>& callback);
	// Java: public Lightning(int from, PointF to, Callback callback) (:45-47)
	Lightning(int from, watabou::utils::PointF to,
	          const spd::Ref<watabou::utils::Callback>& callback);
	// Java: public Lightning(PointF from, PointF to, Callback callback) (:49-51)
	Lightning(watabou::utils::PointF from, watabou::utils::PointF to,
	          const spd::Ref<watabou::utils::Callback>& callback);

	// Java: public Lightning( List<Arc> arcs, Callback callback ) (:53-63)
	Lightning(std::vector<spd::Ref<Arc>> arcs,
	          const spd::Ref<watabou::utils::Callback>& callback);

	// Java: @Override public void update() (:67-85)
	void update() override;
	// Java: @Override public void draw() (:87-92)
	void draw() override;

	// Java: public static class Arc extends Group (:96-155)
	class Arc : public watabou::noosa::Group {
	public:
		// Java: public Arc(int from, int to) (:104-107)
		Arc(int from, int to);
		// Java: public Arc(PointF from, int to) (:109-111)
		Arc(watabou::utils::PointF from, int to);
		// Java: public Arc(int from, PointF to) (:113-115)
		Arc(int from, watabou::utils::PointF to);
		// Java: public Arc(PointF from, PointF to) (:117-133)
		Arc(watabou::utils::PointF from, watabou::utils::PointF to);

		// Java: public void alpha(float alpha) (:135-137)
		void alpha(float alpha);

		// Java: @Override public void update() (:139-153)
		void update() override;

	private:
		// Java: private Image arc1, arc2; (:98)
		spd::Ref<watabou::noosa::Image> arc1;
		spd::Ref<watabou::noosa::Image> arc2;

		// Java: private PointF start, end; (:101)
		watabou::utils::PointF start;
		watabou::utils::PointF end;
	};

private:
	// Java: private static final float DURATION = 0.3f; (:27)
	static constexpr float DURATION = 0.3f;

	// Java: private float life; (:29)
	float life = 0;

	// Java: private List<Arc> arcs; (:31)
	std::vector<spd::Ref<Arc>> arcs;

	// Java: private Callback callback; (:33)
	spd::Ref<watabou::utils::Callback> callback;
};

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
