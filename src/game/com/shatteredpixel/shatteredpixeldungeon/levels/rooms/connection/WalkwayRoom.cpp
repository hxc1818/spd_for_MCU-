// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.connection.
// WalkwayRoom (SPN v4.0.3). See WalkwayRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/connection/WalkwayRoom.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/watabou/utils/Rect.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace connection {

using spd::game::com::watabou::utils::Point;
using spd::game::com::watabou::utils::Rect;

using painters::Painter;

void WalkwayRoom::paint(Level& level) {
	if (spd::Math::min(width(), height()) > 3) {
		Painter::fill(level, *this, 1, Terrain::CHASM);
	}

	PerimeterRoom::paint(level);

	for (Room* r : neigbours) {
		if (r->isInstanceOf(
				"com.shatteredpixel.shatteredpixeldungeon.levels.rooms."
				"connection.BridgeRoom") ||
		    r->isInstanceOf(
				"com.shatteredpixel.shatteredpixeldungeon.levels.rooms."
				"connection.RingBridgeRoom") ||
		    r->isInstanceOf(
				"com.shatteredpixel.shatteredpixeldungeon.levels.rooms."
				"connection.WalkwayRoom")) {
			Rect i = intersect(*r);
			if (i.width() != 0) {
				i.left++;
				i.right--;
			} else {
				i.top++;
				i.bottom--;
			}
			Painter::fill(level, i.left, i.top, i.width() + 1, i.height() + 1,
			              Terrain::CHASM);
		}
	}
}

bool WalkwayRoom::canMerge(Level& l, Room& other, const Point& p,
                           int mergeTerrain) {
	(void)l;
	(void)other;
	(void)p;
	return mergeTerrain == Terrain::CHASM;
}

const char* WalkwayRoom::javaClassName() const { return JAVA_CLASS_NAME; }

bool WalkwayRoom::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, JAVA_CLASS_NAME) == 0 ||
	       PerimeterRoom::isInstanceOf(javaClassName);
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.connection.WalkwayRoom",
	WalkwayRoom);

}  // namespace

}  // namespace connection
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
