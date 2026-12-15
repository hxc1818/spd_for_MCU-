// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.Compass.
// See Compass.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Compass.h"

#include <cmath>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTilemap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.h"
#include "game/com/watabou/noosa/Camera.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

// Java: public Compass( int cell ) (:40-49)
Compass::Compass(int cell) : cell(cell) {
	copy(*get(Icons::COMPASS));
	origin.set(width / 2, RADIUS);

	cellCenter.set(tiles::DungeonTilemap::tileCenterToWorld(cell));
	visible = false;
}

// Java: @Override public void update() (:51-70)
void Compass::update() {
	watabou::noosa::Image::update();

	if (cell < 0 || Dungeon::level == nullptr ||
	    cell >= Dungeon::level->length()) {
		visible = false;
		return;
	}

	visible = Dungeon::level->visited[static_cast<std::size_t>(cell)] != 0 ||
	          Dungeon::level->mapped[static_cast<std::size_t>(cell)] != 0;

	if (visible) {
		if (watabou::noosa::Camera::main == nullptr) return;
		const watabou::utils::PointF& scroll =
		    watabou::noosa::Camera::main->scroll;
		if (!scroll.equals(lastScroll)) {
			lastScroll.set(scroll);
			watabou::utils::PointF center =
			    watabou::noosa::Camera::main->center();
			center.offset(scroll);
			angle = static_cast<float>(std::atan2(
			            static_cast<double>(cellCenter.x - center.x),
			            static_cast<double>(center.y - cellCenter.y))) *
			        RAD_2_G;
		}
	}
}

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
