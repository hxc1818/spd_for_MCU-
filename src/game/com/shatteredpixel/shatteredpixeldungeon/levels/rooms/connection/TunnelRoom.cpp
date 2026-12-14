// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.connection.TunnelRoom
// (SPN v4.0.3). See TunnelRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/connection/TunnelRoom.h"

#include <cmath>
#include <cstdint>
#include <cstring>

#include "compat/java_string.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/watabou/utils/GameMath.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/PointF.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace connection {

using spd::game::com::watabou::utils::GameMath;
using spd::game::com::watabou::utils::PathFinder;
using spd::game::com::watabou::utils::Point;
using spd::game::com::watabou::utils::PointF;
using spd::game::com::watabou::utils::Random;
using spd::game::com::watabou::utils::Rect;

using painters::Painter;

namespace {

// Java map[...] would throw on a bad index; C++ vector[] would be UB.
int32_t& mapAt(Level& level, int cell) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.map.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "TunnelRoom: map index %d, map %d", cell,
		                        static_cast<int>(level.map.size()));
	}
	return level.map[static_cast<size_t>(cell)];
}

}  // namespace

// Java: public void paint(Level level)
void TunnelRoom::paint(Level& level) {
	const int floor = level.tunnelTile();

	const Rect c = getConnectionSpace();

	for (const spd::Ref<Door>& doorRef : connected.values()) {
		if (doorRef == nullptr) {
			spd::throwJavaException("NullPointerException",
			                        "TunnelRoom::paint(): null Door");
		}
		const Door& door = *doorRef;

		Point start(door);
		if (start.x == left) {
			start.x++;
		} else if (start.y == top) {
			start.y++;
		} else if (start.x == right) {
			start.x--;
		} else if (start.y == bottom) {
			start.y--;
		}

		int rightShift;
		int downShift;

		if (start.x < c.left) {
			rightShift = c.left - start.x;
		} else if (start.x > c.right) {
			rightShift = c.right - start.x;
		} else {
			rightShift = 0;
		}

		if (start.y < c.top) {
			downShift = c.top - start.y;
		} else if (start.y > c.bottom) {
			downShift = c.bottom - start.y;
		} else {
			downShift = 0;
		}

		Point mid;
		Point end;
		// always goes inward first
		if (door.x == left || door.x == right) {
			mid = Point(start.x + rightShift, start.y);
			end = Point(mid.x, mid.y + downShift);
		} else {
			mid = Point(start.x, start.y + downShift);
			end = Point(mid.x + rightShift, mid.y);
		}

		Painter::drawLine(level, start, mid, floor);
		Painter::drawLine(level, mid, end, floor);
	}

	// fill in an extra diagonal tile at center randomly if we're a larger
	// room with many connections, which makes the shape a bit more varied.
	if (width() >= 7 && height() >= 7 && connected.size() >= 4 &&
	    c.square() == 0) {
		const int cell = level.pointToCell(Point(c.left, c.top));
		const int ofs = 2 * Random::Int(4);

		// check that it doesn't create an extra tile of tunnel before doing so
		if (mapAt(level, cell + PathFinder::CIRCLE8[static_cast<size_t>((ofs + 7) % 8)]) == floor &&
		    mapAt(level, cell + PathFinder::CIRCLE8[static_cast<size_t>((ofs + 1) % 8)]) == floor) {
			Painter::set(level, cell + PathFinder::CIRCLE8[static_cast<size_t>(ofs)], floor);
		}
	}

	for (const spd::Ref<Door>& doorRef : connected.values()) {
		if (doorRef == nullptr) {
			spd::throwJavaException("NullPointerException",
			                        "TunnelRoom::paint(): null Door");
		}
		doorRef->set(Door::Type::TUNNEL);
	}
}

// Java: protected Rect getConnectionSpace()
Rect TunnelRoom::getConnectionSpace() {
	const Point c = getDoorCenter();
	return Rect(c.x, c.y, c.x, c.y);
}

// Java: protected final Point getDoorCenter()
Point TunnelRoom::getDoorCenter() {
	PointF doorCenter(0.0f, 0.0f);

	for (const spd::Ref<Door>& doorRef : connected.values()) {
		if (doorRef == nullptr) {
			spd::throwJavaException("NullPointerException",
			                        "TunnelRoom::getDoorCenter(): null Door");
		}
		doorCenter.x += static_cast<float>(doorRef->x);
		doorCenter.y += static_cast<float>(doorRef->y);
	}

	if (connected.size() == 0) {
		spd::throwJavaException("ArithmeticException",
		                        "TunnelRoom::getDoorCenter(): no doors");
	}
	Point c(spd::Math::toInt(static_cast<float>(doorCenter.x)) / connected.size(),
	        spd::Math::toInt(static_cast<float>(doorCenter.y)) / connected.size());
	if (Random::Float() < std::fmod(doorCenter.x, 1.0f)) c.x++;
	if (Random::Float() < std::fmod(doorCenter.y, 1.0f)) c.y++;
	c.x = spd::Math::toInt(GameMath::gate(
		static_cast<float>(left + 1), static_cast<float>(c.x),
		static_cast<float>(right - 1)));
	c.y = spd::Math::toInt(GameMath::gate(
		static_cast<float>(top + 1), static_cast<float>(c.y),
		static_cast<float>(bottom - 1)));

	return c;
}

const char* TunnelRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

bool TunnelRoom::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, JAVA_CLASS_NAME) == 0 ||
	       ConnectionRoom::isInstanceOf(javaClassName);
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.connection.TunnelRoom",
	TunnelRoom);

}  // namespace

}  // namespace connection
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
