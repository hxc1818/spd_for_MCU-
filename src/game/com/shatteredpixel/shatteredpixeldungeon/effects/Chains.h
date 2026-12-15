// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.Chains
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/effects/
//   Chains.java
//
// WHAT THIS IS: a chain of small chain-link images that stretches from one
// point to another over a distance-dependent duration, then fires a callback.
//
// PORT NOTES
//   * Java stores `Image[] chains` and also adds every element to the group.
//     The port keeps `std::vector<spd::Ref<Image>> chains` and the same
//     add() calls (the group's Ref keeps each image alive; the vector is the
//     Java array).
//   * `Callback` is an interface in Java; the field holds spd::Ref<Callback>
//     (Callback.h's ownership convention: callbacks outlive the call that
//     created them).
//   * PointF is a mutable reference type in Java and a value type here, so
//     `from`/`to` are stored by value: callers hand in freshly built points,
//     and the effect only reads them. This pins the same coordinates.
#pragma once

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Effects.h"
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

class Chains : public watabou::noosa::Group {
public:
	// Java: public Chains(int from, int to, Effects.Type type,
	//                     Callback callback) (:45-51)
	Chains(int from, int to, Effects::Type type,
	       const spd::Ref<watabou::utils::Callback>& callback);

	// Java: public Chains(PointF from, PointF to, Effects.Type type,
	//                      Callback callback) (:53-79)
	Chains(watabou::utils::PointF from, watabou::utils::PointF to,
	       Effects::Type type,
	       const spd::Ref<watabou::utils::Callback>& callback);

	// Java: @Override public void update() (:81-101)
	void update() override;

private:
	// Java: private float spent = 0f; private float duration; (:29-30)
	float spent = 0.0f;
	float duration = 0;

	// Java: private Callback callback; (:32)
	spd::Ref<watabou::utils::Callback> callback;

	// Java: private Image[] chains; private int numChains; (:34-35)
	std::vector<spd::Ref<watabou::noosa::Image>> chains;
	int numChains = 0;
	// Java: private float distance; private float rotation = 0; (:36-37)
	float distance = 0;
	float rotation = 0;

	// Java: private PointF from, to; (:39)
	watabou::utils::PointF from;
	watabou::utils::PointF to;
};

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
