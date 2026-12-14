// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.connection.
// PerimeterRoom (SPN v4.0.3). See PerimeterRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/connection/PerimeterRoom.h"

#include <climits>
#include <cstring>

#include "compat/java_string.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace connection {

using spd::game::com::watabou::utils::Point;

using painters::Painter;

bool PerimeterRoom::cornersValid = false;
Point PerimeterRoom::corners[4];

void PerimeterRoom::paint(Level& level) {
	const int floor = level.tunnelTile();

	fillPerimiterPaths(level, *this, floor);

	for (const spd::Ref<Door>& door : connected.values()) {
		if (door == nullptr) {
			spd::throwJavaException("NullPointerException",
			                        "PerimeterRoom::paint(): null Door");
		}
		door->set(Door::Type::TUNNEL);
	}
}

// Java: public static void fillPerimiterPaths( Level l, Room r, int floor )
void PerimeterRoom::fillPerimiterPaths(Level& l, Room& r, int floor) {
	cornersValid = false;

	spd::ArrayList<Point> pointsToFill;
	for (const spd::Ref<Door>& door : r.connected.values()) {
		if (door == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"PerimeterRoom::fillPerimiterPaths(): null Door");
		}
		Point p(*door);
		if (p.y == r.top) {
			p.y++;
		} else if (p.y == r.bottom) {
			p.y--;
		} else if (p.x == r.left) {
			p.x++;
		} else {
			p.x--;
		}
		pointsToFill.add(p);
	}

	spd::ArrayList<Point> pointsFilled;
	// Java: pointsToFill.remove(0) -> IndexOutOfBoundsException when empty.
	pointsFilled.add(pointsToFill.remove(0));

	Point from;
	Point to;
	size_t toIndex = 0;
	int shortestDistance;
	while (!pointsToFill.isEmpty()) {
		shortestDistance = INT_MAX;
		for (const Point& f : pointsFilled) {
			for (size_t ti = 0; ti < pointsToFill.vec().size(); ti++) {
				const Point& t = pointsToFill.vec()[ti];
				const int dist = distanceBetweenPoints(r, f, t);
				if (dist < shortestDistance) {
					from = f;
					to = t;
					toIndex = ti;
					shortestDistance = dist;
				}
			}
		}
		fillBetweenPoints(l, r, from, to, floor);
		pointsFilled.add(to);
		// Java references the very element it iterated, so this removes that
		// element; toIndex keeps the same identity without Point::equals.
		pointsToFill.remove(static_cast<int>(toIndex));
	}
}

// Java: private static int spaceBetween(int a, int b)
int PerimeterRoom::spaceBetween(int a, int b) {
	return spd::Math::abs(a - b) - 1;
}

// Java: private static int distanceBetweenPoints(Room r, Point a, Point b)
int PerimeterRoom::distanceBetweenPoints(Room& r, const Point& a,
                                        const Point& b) {
	// on the same side
	if (((a.x == r.left + 1 || a.x == r.right - 1) && a.y == b.y) ||
	    ((a.y == r.top + 1 || a.y == r.bottom - 1) && a.x == b.x)) {
		return spd::Math::max(spaceBetween(a.x, b.x),
		                      spaceBetween(a.y, b.y));
	}

	// otherwise... subtract 1 at the end to account for overlap
	return spd::Math::min(spaceBetween(r.left, a.x) +
	                          spaceBetween(r.left, b.x),
	                      spaceBetween(r.right, a.x) +
	                          spaceBetween(r.right, b.x)) +
	       spd::Math::min(spaceBetween(r.top, a.y) +
	                          spaceBetween(r.top, b.y),
	                      spaceBetween(r.bottom, a.y) +
	                          spaceBetween(r.bottom, b.y)) -
	       1;
}

// Java: private static void fillBetweenPoints(Level level, Room r, Point from,
//                                              Point to, int floor)
void PerimeterRoom::fillBetweenPoints(Level& level, Room& r, const Point& from,
                                      const Point& to, int floor) {
	// doors are along the same side
	if (((from.x == r.left + 1 || from.x == r.right - 1) && from.x == to.x) ||
	    ((from.y == r.top + 1 || from.y == r.bottom - 1) && from.y == to.y)) {
		Painter::fill(level, spd::Math::min(from.x, to.x),
		              spd::Math::min(from.y, to.y),
		              spaceBetween(from.x, to.x) + 2,
		              spaceBetween(from.y, to.y) + 2, floor);
		return;
	}

	// set up corners
	if (!cornersValid) {
		corners[0] = Point(r.left + 1, r.top + 1);
		corners[1] = Point(r.right - 1, r.top + 1);
		corners[2] = Point(r.right - 1, r.bottom - 1);
		corners[3] = Point(r.left + 1, r.bottom - 1);
		cornersValid = true;
	}

	// doors on adjacent sides
	for (const Point& c : corners) {
		if ((c.x == from.x || c.y == from.y) &&
		    (c.x == to.x || c.y == to.y)) {
			Painter::drawLine(level, from, c, floor);
			Painter::drawLine(level, c, to, floor);
			return;
		}
	}

	// doors on opposite sides
	Point side;
	if (from.y == r.top + 1 || from.y == r.bottom - 1) {
		// connect along the left, or right side
		if (spaceBetween(r.left, from.x) + spaceBetween(r.left, to.x) <=
		    spaceBetween(r.right, from.x) + spaceBetween(r.right, to.x)) {
			side = Point(r.left + 1, r.top + r.height() / 2);
		} else {
			side = Point(r.right - 1, r.top + r.height() / 2);
		}
	} else {
		// connect along the top, or bottom side
		if (spaceBetween(r.top, from.y) + spaceBetween(r.top, to.y) <=
		    spaceBetween(r.bottom, from.y) + spaceBetween(r.bottom, to.y)) {
			side = Point(r.left + r.width() / 2, r.top + 1);
		} else {
			side = Point(r.left + r.width() / 2, r.bottom - 1);
		}
	}
	// treat this as two connections with adjacent sides
	fillBetweenPoints(level, r, from, side, floor);
	fillBetweenPoints(level, r, side, to, floor);
}

const char* PerimeterRoom::javaClassName() const { return JAVA_CLASS_NAME; }

bool PerimeterRoom::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, JAVA_CLASS_NAME) == 0 ||
	       ConnectionRoom::isInstanceOf(javaClassName);
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.connection.PerimeterRoom",
	PerimeterRoom);

}  // namespace

}  // namespace connection
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
