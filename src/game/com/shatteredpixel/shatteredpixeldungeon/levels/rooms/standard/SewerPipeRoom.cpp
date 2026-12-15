// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.SewerPipeRoom
// (SPN v4.0.3). See SewerPipeRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/SewerPipeRoom.h"

#include <cmath>
#include <cstdint>
#include <cstring>

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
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
namespace standard {

using spd::game::com::watabou::utils::GameMath;
using spd::game::com::watabou::utils::PathFinder;
using spd::game::com::watabou::utils::Point;
using spd::game::com::watabou::utils::PointF;
using spd::game::com::watabou::utils::Random;
using spd::game::com::watabou::utils::Rect;

using painters::Painter;

namespace {

// Java map[...] throws on a bad index; C++ vector[] would be UB.
int32_t& mapAt(Level& level, int cell) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.map.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "SewerPipeRoom: map index %d, map %d", cell,
		                        static_cast<int>(level.map.size()));
	}
	return level.map[static_cast<size_t>(cell)];
}

}  // namespace

// Java's instance initialiser dispatches sizeCatProbs() virtually; the
// deferred tag keeps the draw count at one with the override below.
SewerPipeRoom::SewerPipeRoom() : StandardRoom(StandardRoom::DeferSizeCat{}) {
	setSizeCat();
}

// Java: @Override public int minWidth() { return Math.max(7, super.minWidth()); }
// (:40-42)
int SewerPipeRoom::minWidth() const {
	return spd::Math::max(7, StandardRoom::minWidth());
}

// Java: @Override public int minHeight() (:45-47)
int SewerPipeRoom::minHeight() const {
	return spd::Math::max(7, StandardRoom::minHeight());
}

// Java: @Override public float[] sizeCatProbs() { return new float[]{3, 2, 1}; }
// (:50-52)
std::array<float, 3> SewerPipeRoom::sizeCatProbs() const {
	return {3.0f, 2.0f, 1.0f};
}

// Java: @Override public boolean canMerge(Level l, Room other, Point p,
//                                          int mergeTerrain) { return false; }
// (:55-57)
bool SewerPipeRoom::canMerge(Level& l, Room& other, const Point& p,
                             int mergeTerrain) {
	(void)l;
	(void)other;
	(void)p;
	(void)mergeTerrain;
	return false;
}

// Java: @Override public boolean canConnect(Point p) (:60-63)
// refuses connections next to corners
bool SewerPipeRoom::canConnect(const Point& p) const {
	return Room::canConnect(p) &&
	       ((p.x > left + 1 && p.x < right - 1) ||
	        (p.y > top + 1 && p.y < bottom - 1));
}

// Java: @Override public void paint(Level level) (:67-205)
void SewerPipeRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);

	const Rect c = getConnectionSpace();

	// connect via center with 1 door or 2 doors on standard size, otherwise
	// use edges
	if (connected.size() == 1 ||
	    (connected.size() == 2 && sizeCat == &SizeCategory::NORMAL)) {
		for (const auto& entry : connected.entries()) {
			if (entry.value == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"SewerPipeRoom::paint(): connected room has no Door yet");
			}
			const Door& door = *entry.value;

			Point start(door);
			if (start.x == left) {
				start.x += 2;
			} else if (start.y == top) {
				start.y += 2;
			} else if (start.x == right) {
				start.x -= 2;
			} else if (start.y == bottom) {
				start.y -= 2;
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

			// always goes inward first
			Point mid;
			Point end;
			if (door.x == left || door.x == right) {
				mid.set(start.x + rightShift, start.y);
				end.set(mid.x, mid.y + downShift);
			} else {
				mid.set(start.x, start.y + downShift);
				end.set(mid.x + rightShift, mid.y);
			}

			Painter::drawLine(level, start, mid, Terrain::WATER);
			Painter::drawLine(level, mid, end, Terrain::WATER);
		}
	} else {
		spd::ArrayList<Point> doorPoints;
		for (const auto& entry : connected.entries()) {
			if (entry.value == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"SewerPipeRoom::paint(): connected room has no Door yet");
			}
			doorPoints.add(Point(*entry.value));
		}

		// if we only have two doors, add a phantom 3rd door along an empty wall
		// This guarantees a minimum open space for larger pipe rooms
		if (doorPoints.size() == 2) {
			Point p;
			bool valid;

			do {
				valid = true;
				if (Random::Int(2) == 0) {
					p.x = Random::Int(2) == 0 ? left : right;
					p.y = Random::IntRange(top + 2, bottom - 2);
				} else {
					p.x = Random::IntRange(left + 2, right - 2);
					p.y = Random::Int(2) == 0 ? top : bottom;
				}

				for (const auto& entry : connected.entries()) {
					if (entry.value == nullptr) {
						spd::throwJavaException(
							"NullPointerException",
							"SewerPipeRoom::paint(): connected room has no "
							"Door yet");
					}
					if (entry.value->x == p.x || entry.value->y == p.y) {
						valid = false;
					}
				}

			} while (!valid);
			doorPoints.add(p);
		}

		spd::ArrayList<Point> pointsToFill;
		for (const Point& door : doorPoints) {
			Point p(door);
			if (p.y == top) {
				p.y += 2;
			} else if (p.y == bottom) {
				p.y -= 2;
			} else if (p.x == left) {
				p.x += 2;
			} else {
				p.x -= 2;
			}
			pointsToFill.add(p);
		}

		spd::ArrayList<Point> pointsFilled;
		pointsFilled.add(pointsToFill.remove(0));

		// Java keeps `from`/`to` references into the two lists; indices are
		// the same selection and stay valid across the later remove().
		while (!pointsToFill.isEmpty()) {
			int shortestDistance = spd::Integer::MAX_VALUE;
			int fromIndex = -1;
			int toIndex = -1;
			for (int fi = 0; fi < pointsFilled.size(); fi++) {
				for (int ti = 0; ti < pointsToFill.size(); ti++) {
					const int dist = distanceBetweenPoints(
						pointsFilled.get(fi), pointsToFill.get(ti));
					if (dist < shortestDistance) {
						fromIndex = fi;
						toIndex = ti;
						shortestDistance = dist;
					}
				}
			}
			const Point to = pointsToFill.get(toIndex);
			fillBetweenPoints(level, pointsFilled.get(fromIndex), to,
			                  Terrain::WATER);
			pointsFilled.add(to);
			pointsToFill.remove(toIndex);
		}
	}

	for (const Point& p : getPoints()) {
		const int cell = level.pointToCell(p);
		if (mapAt(level, cell) == Terrain::WATER) {
			for (const int32_t i : PathFinder::NEIGHBOURS8) {
				if (mapAt(level, cell + i) == Terrain::WALL) {
					Painter::set(level, cell + i, Terrain::EMPTY);
				}
			}
		}
	}

	for (const auto& entry : connected.entries()) {
		if (entry.value == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"SewerPipeRoom::paint(): connected room has no Door yet");
		}
		Room& r = *entry.key;
		const spd::Ref<Door>& doorRef = entry.value;
		if (r.isInstanceOf(JAVA_CLASS_NAME)) {
			const Door& door = *doorRef;
			Painter::fill(level, door.x - 1, door.y - 1, 3, 3, Terrain::EMPTY);
			if (door.x == left || door.x == right) {
				Painter::fill(level, door.x - 1, door.y, 3, 1, Terrain::WATER);
			} else {
				Painter::fill(level, door.x, door.y - 1, 1, 3, Terrain::WATER);
			}
			doorRef->set(Door::Type::WATER);
		} else {
			doorRef->set(Door::Type::REGULAR);
		}
	}
}

// Java: protected Rect getConnectionSpace() (:209-213)
// returns the space which all doors must connect to (usually 1 cell, but can be
// more). Note that, like rooms, this space is inclusive to its right and bottom
// sides.
Rect SewerPipeRoom::getConnectionSpace() {
	const Point c = connected.size() <= 1 ? center() : getDoorCenter();

	return Rect(c.x, c.y, c.x, c.y);
}

// Java: @Override public boolean canPlaceWater(Point p) (:216-218)
bool SewerPipeRoom::canPlaceWater(const Point& p) const {
	(void)p;
	return false;
}

// Java: protected final Point getDoorCenter() (:221-236)
// returns a point equidistant from all doors this room has
Point SewerPipeRoom::getDoorCenter() {
	PointF doorCenter(0.0f, 0.0f);

	for (const auto& entry : connected.entries()) {
		if (entry.value == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"SewerPipeRoom::getDoorCenter(): connected room has no Door "
				"yet");
		}
		doorCenter.x += static_cast<float>(entry.value->x);
		doorCenter.y += static_cast<float>(entry.value->y);
	}

	if (connected.size() == 0) {
		// Java divides by zero (ArithmeticException) for an unconnected room.
		spd::throwJavaException("ArithmeticException",
		                        "SewerPipeRoom::getDoorCenter(): no doors");
	}
	Point c(spd::Math::toInt(doorCenter.x) / connected.size(),
	        spd::Math::toInt(doorCenter.y) / connected.size());
	if (Random::Float() < std::fmod(doorCenter.x, 1.0f)) c.x++;
	if (Random::Float() < std::fmod(doorCenter.y, 1.0f)) c.y++;
	c.x = spd::Math::toInt(GameMath::gate(static_cast<float>(left + 2),
	                                     static_cast<float>(c.x),
	                                     static_cast<float>(right - 2)));
	c.y = spd::Math::toInt(GameMath::gate(static_cast<float>(top + 2),
	                                     static_cast<float>(c.y),
	                                     static_cast<float>(bottom - 2)));

	return c;
}

// Java: private int spaceBetween(int a, int b) (:238-240)
int SewerPipeRoom::spaceBetween(int a, int b) const {
	return spd::Math::abs(a - b) - 1;
}

// Java: private int distanceBetweenPoints(Point a, Point b) (:243-260)
// gets the path distance between two points
int SewerPipeRoom::distanceBetweenPoints(const Point& a, const Point& b) const {
	// on the same side
	if (((a.x == left + 2 || a.x == right - 2) && a.y == b.y) ||
	    ((a.y == top + 2 || a.y == bottom - 2) && a.x == b.x)) {
		return spd::Math::max(spaceBetween(a.x, b.x), spaceBetween(a.y, b.y));
	}

	// otherwise...
	// subtract 1 at the end to account for overlap
	return spd::Math::min(spaceBetween(left, a.x) + spaceBetween(left, b.x),
	                      spaceBetween(right, a.x) + spaceBetween(right, b.x)) +
	       spd::Math::min(spaceBetween(top, a.y) + spaceBetween(top, b.y),
	                      spaceBetween(bottom, a.y) +
	                          spaceBetween(bottom, b.y)) -
	       1;
}

// Java: private void fillBetweenPoints(Level level, Point from, Point to,
//                                      int floor) (:265-320)
// picks the smallest path to fill between two points
void SewerPipeRoom::fillBetweenPoints(Level& level, const Point& from,
                                      const Point& to, int floor) {
	// doors are along the same side
	if (((from.x == left + 2 || from.x == right - 2) && from.x == to.x) ||
	    ((from.y == top + 2 || from.y == bottom - 2) && from.y == to.y)) {
		Painter::fill(level, spd::Math::min(from.x, to.x),
		              spd::Math::min(from.y, to.y),
		              spaceBetween(from.x, to.x) + 2,
		              spaceBetween(from.y, to.y) + 2, floor);
		return;
	}

	// set up corners
	if (!corners.has_value()) {
		corners.emplace();
		(*corners)[0].set(left + 2, top + 2);
		(*corners)[1].set(right - 2, top + 2);
		(*corners)[2].set(right - 2, bottom - 2);
		(*corners)[3].set(left + 2, bottom - 2);
	}

	// doors on adjacent sides
	for (const Point& corner : *corners) {
		if ((corner.x == from.x || corner.y == from.y) &&
		    (corner.x == to.x || corner.y == to.y)) {
			Painter::drawLine(level, from, corner, floor);
			Painter::drawLine(level, corner, to, floor);
			return;
		}
	}

	// doors on opposite sides
	Point side;
	if (from.y == top + 2 || from.y == bottom - 2) {
		// connect along the left, or right side
		if (spaceBetween(left, from.x) + spaceBetween(left, to.x) <=
		    spaceBetween(right, from.x) + spaceBetween(right, to.x)) {
			side.set(left + 2, top + height() / 2);
		} else {
			side.set(right - 2, top + height() / 2);
		}

	} else {
		// connect along the top, or bottom side
		if (spaceBetween(top, from.y) + spaceBetween(top, to.y) <=
		    spaceBetween(bottom, from.y) + spaceBetween(bottom, to.y)) {
			side.set(left + width() / 2, top + 2);
		} else {
			side.set(left + width() / 2, bottom - 2);
		}
	}
	// treat this as two connections with adjacent sides
	fillBetweenPoints(level, from, side, floor);
	fillBetweenPoints(level, side, to, floor);
}

// Java's `r instanceof SewerPipeRoom` in paint().
bool SewerPipeRoom::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, JAVA_CLASS_NAME) == 0 ||
	       StandardRoom::isInstanceOf(javaClassName);
}

const char* SewerPipeRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

namespace {

const bool kRegisteredSewerPipeRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.SewerPipeRoom",
	SewerPipeRoom);

}  // namespace

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
