// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.BusyIndicator.
// See BusyIndicator.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BusyIndicator.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

// Java: public BusyIndicator() (:29-35)
BusyIndicator::BusyIndicator() {
	copy(*get(Icons::BUSY));

	origin.set(width / 2, height / 2);
	angularSpeed = 720;
}

// Java: @Override public void update() (:37-41)
void BusyIndicator::update() {
	watabou::noosa::Image::update();

	// Java would NPE on a null hero; outside a run the port hides the icon.
	visible = Dungeon::hero != nullptr &&
	          Dungeon::hero->isAlive() && !Dungeon::hero->ready_;
}

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
