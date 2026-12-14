// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.connection.
// RingTunnelRoom (SPN v4.0.3). See RingTunnelRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/connection/RingTunnelRoom.h"

#include <cstring>

#include "compat/java_string.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/watabou/utils/GameMath.h"
#include "game/com/watabou/utils/Point.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace connection {

using spd::game::com::watabou::utils::GameMath;
using spd::game::com::watabou::utils::Point;
using spd::game::com::watabou::utils::Rect;

using painters::Painter;

int RingTunnelRoom::minWidth() const {
	return spd::Math::max(5, TunnelRoom::minWidth());
}

int RingTunnelRoom::minHeight() const {
	return spd::Math::max(5, TunnelRoom::minHeight());
}

void RingTunnelRoom::paint(Level& level) {
	TunnelRoom::paint(level);

	const int floor = level.tunnelTile();

	const Rect ring = getConnectionSpace();

	Painter::fill(level, ring.left, ring.top, 3, 3, floor);
	Painter::fill(level, ring.left + 1, ring.top + 1, 1, 1, Terrain::WALL);
}

Rect RingTunnelRoom::getConnectionSpace() {
	if (!hasConnSpace) {
		Point c = getDoorCenter();

		c.x = spd::Math::toInt(GameMath::gate(
			static_cast<float>(left + 2), static_cast<float>(c.x),
			static_cast<float>(right - 2)));
		c.y = spd::Math::toInt(GameMath::gate(
			static_cast<float>(top + 2), static_cast<float>(c.y),
			static_cast<float>(bottom - 2)));

		connSpace = Rect(c.x - 1, c.y - 1, c.x + 1, c.y + 1);
		hasConnSpace = true;
	}
	return connSpace;
}

const char* RingTunnelRoom::javaClassName() const { return JAVA_CLASS_NAME; }

bool RingTunnelRoom::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, JAVA_CLASS_NAME) == 0 ||
	       TunnelRoom::isInstanceOf(javaClassName);
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.connection.RingTunnelRoom",
	RingTunnelRoom);

}  // namespace

}  // namespace connection
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
