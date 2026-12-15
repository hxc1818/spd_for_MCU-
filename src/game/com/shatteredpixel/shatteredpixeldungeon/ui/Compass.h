// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.Compass
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/ui/
//   Compass.java
//
// WHAT THIS IS: the little arrow that points from the camera centre toward a
// target cell. It only appears once the cell has been visited or mapped, and
// recomputes its angle whenever the main camera scrolls.
#pragma once

#include "compat/compat.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/utils/PointF.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

class Compass : public watabou::noosa::Image {
public:
	// Java: private static final float RAD_2_G = 180f / 3.1415926f;
	static constexpr float RAD_2_G = 180.0f / 3.1415926f;
	// Java: private static final float RADIUS = 12;
	static constexpr float RADIUS = 12.0f;

	// Java: public Compass( int cell )
	explicit Compass(int cell);

	// Java: @Override public void update()
	void update() override;

private:
	// Java: private int cell;
	int cell = 0;
	// Java: private PointF cellCenter;
	watabou::utils::PointF cellCenter;
	// Java: private PointF lastScroll = new PointF();
	watabou::utils::PointF lastScroll;
};

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
