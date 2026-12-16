// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.BusyIndicator
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/ui/
//   BusyIndicator.java
//
// WHAT THIS IS: the spinning "busy" icon. It copies Icons.BUSY, rotates around
// its own centre (angularSpeed 720) and is only visible while the hero is
// alive but not ready for input.
#pragma once

#include "compat/compat.h"
#include "game/com/watabou/noosa/Image.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

class BusyIndicator : public watabou::noosa::Image {
public:
	BusyIndicator();

	// Java: @Override public void update()
	void update() override;
};

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
