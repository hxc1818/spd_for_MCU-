// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.
// RegionDecoBridgeRoom (SPN v4.0.3). See RegionDecoBridgeRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/RegionDecoBridgeRoom.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <vector>

#include "compat/java_math.h"
#include "compat/java_list.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {

using spd::game::com::watabou::utils::Point;
using spd::game::com::watabou::utils::Random;
using spd::game::com::watabou::utils::Rect;

using painters::Painter;

namespace {

// Java indexes level.map unchecked; a bad cell is an
// ArrayIndexOutOfBoundsException there, never undefined behaviour.
int32_t mapAt(const Level& level, int cell) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.map.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "RegionDecoBridgeRoom: map index %d, map %d",
		                        cell,
		                        static_cast<int>(level.map.size()));
	}
	return level.map[static_cast<size_t>(cell)];
}

// Stable index sort of points by x (Java: Collections.sort, which is stable).
void sortPointsByX(spd::ArrayList<Point>& points) {
	std::vector<size_t> order;
	order.reserve(static_cast<size_t>(points.size()));
	for (int i = 0; i < points.size(); i++) {
		order.push_back(static_cast<size_t>(i));
	}
	std::stable_sort(order.begin(), order.end(),
	                 [&points](size_t a, size_t b) {
		                 return points.get(static_cast<int>(a)).x <
		                        points.get(static_cast<int>(b)).x;
	                 });
	// Rebuild by copy CONSTRUCTION, never Point assignment (-Wdeprecated-copy).
	spd::ArrayList<Point> sorted;
	for (size_t i : order) {
		sorted.add(points.get(static_cast<int>(i)));
	}
	points = std::move(sorted);
}

// Stable index sort of points by y.
void sortPointsByY(spd::ArrayList<Point>& points) {
	std::vector<size_t> order;
	order.reserve(static_cast<size_t>(points.size()));
	for (int i = 0; i < points.size(); i++) {
		order.push_back(static_cast<size_t>(i));
	}
	std::stable_sort(order.begin(), order.end(),
	                 [&points](size_t a, size_t b) {
		                 return points.get(static_cast<int>(a)).y <
		                        points.get(static_cast<int>(b)).y;
	                 });
	spd::ArrayList<Point> sorted;
	for (size_t i : order) {
		sorted.add(points.get(static_cast<int>(i)));
	}
	points = std::move(sorted);
}

}  // namespace

RegionDecoBridgeRoom::RegionDecoBridgeRoom()
	: StandardRoom(StandardRoom::DeferSizeCat{}) {
	setSizeCat();
}

// Java: @Override public float[] sizeCatProbs() { return new float[]{2, 1, 0}; }
// (:30-32)
std::array<float, 3> RegionDecoBridgeRoom::sizeCatProbs() const {
	return {2.0f, 1.0f, 0.0f};
}

// Java: StandardBridgeRoom @Override public int minWidth()
// { return Math.max(5, super.minWidth()); } (StandardBridgeRoom.java:38-40)
int RegionDecoBridgeRoom::minWidth() const {
	return spd::Math::max(5, StandardRoom::minWidth());
}

// Java: StandardBridgeRoom @Override public int minHeight() (:43-45)
int RegionDecoBridgeRoom::minHeight() const {
	return spd::Math::max(5, StandardRoom::minHeight());
}

// Java: StandardBridgeRoom @Override public boolean canMerge(Level l,
//     Room other, Point p, int mergeTerrain) (StandardBridgeRoom.java:48-52)
bool RegionDecoBridgeRoom::canMerge(
	Level& l, Room& other, const Point& p, int mergeTerrain) {
	(void)other;
	(void)mergeTerrain;
	const int cell = l.pointToCell(pointInside(p, 1));
	return mapAt(l, cell) != spaceTile();
}

// Java: StandardBridgeRoom @Override public boolean canPlaceItem(Point p,
//     Level l) (StandardBridgeRoom.java:54-57)
bool RegionDecoBridgeRoom::canPlaceItem(const Point& p, Level& l) const {
	return StandardRoom::canPlaceItem(p, l) &&
	       (spaceRect == nullptr || !spaceRect->inside(p));
}

// Java: StandardBridgeRoom @Override public boolean canPlaceCharacter(
//     Point p, Level l) (StandardBridgeRoom.java:59-62)
bool RegionDecoBridgeRoom::canPlaceCharacter(const Point& p, Level& l) const {
	return StandardRoom::canPlaceCharacter(p, l) &&
	       (spaceRect == nullptr || !spaceRect->inside(p));
}

// Java: StandardBridgeRoom @Override public void paint(Level level)
// (StandardBridgeRoom.java:68-174).
void RegionDecoBridgeRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::EMPTY);

	// Prefer to place the bridge space to segment the most doors, or the
	// most space in the room.
	int doorsXY = 0;
	for (const auto& entry : connected.entries()) {
		if (entry.value == nullptr) {
			// Java dereferences the null Door here.
			spd::throwJavaException(
				"NullPointerException",
				"RegionDecoBridgeRoom::paint(): connected room has no Door "
				"yet");
		}
		entry.value->set(Door::Type::REGULAR);
		if (entry.value->x == left || entry.value->x == right) {
			doorsXY++;
		} else {
			doorsXY--;
		}
	}
	doorsXY += (width() - height()) / 2;

	if (doorsXY > 0 || (doorsXY == 0 && Random::Int(2) == 0)) {
		spd::ArrayList<Point> spacePoints;
		for (const auto& entry : connected.entries()) {
			if (entry.value == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"RegionDecoBridgeRoom::paint(): connected room has no "
					"Door yet");
			}
			if (entry.value->y == top || entry.value->y == bottom) {
				spacePoints.add(*entry.value);
			}
		}

		// Add fake doors for very left/right.
		spacePoints.add(Point(left + 1, 0));
		spacePoints.add(Point(right - 1, 0));

		// Java: Collections.sort(spacePoints, comparator d1.x - d2.x).
		sortPointsByX(spacePoints);

		int spaceStart = -1;
		int spaceEnd = -1;
		for (int i = 0; i < spacePoints.size() - 1; i++) {
			if (spaceEnd - spaceStart <
			    spacePoints.get(i + 1).x - spacePoints.get(i).x) {
				spaceStart = spacePoints.get(i).x;
				spaceEnd = spacePoints.get(i + 1).x;
			}
		}

		while (spaceEnd - spaceStart > maxBridgeWidth(width()) + 1) {
			if (Random::Int(2) == 0) {
				spaceStart++;
			} else {
				spaceEnd--;
			}
		}

		spaceRect = spd::makeRef<Rect>(spaceStart + 1, top + 1, spaceEnd, bottom);

		const int bridgeY =
			Random::NormalIntRange(spaceRect->top + 1, spaceRect->bottom - 2);
		bridgeRect = spd::makeRef<Rect>(spaceRect->left, bridgeY,
		                                spaceRect->right, bridgeY + 1);

	} else {
		spd::ArrayList<Point> spacePoints;
		for (const auto& entry : connected.entries()) {
			if (entry.value == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"RegionDecoBridgeRoom::paint(): connected room has no "
					"Door yet");
			}
			if (entry.value->x == left || entry.value->x == right) {
				spacePoints.add(*entry.value);
			}
		}

		// Add fake doors for very top/bottom.
		spacePoints.add(Point(0, top + 1));
		spacePoints.add(Point(0, bottom - 1));

		// Java: Collections.sort(spacePoints, comparator d1.y - d2.y).
		sortPointsByY(spacePoints);

		int spaceStart = -1;
		int spaceEnd = -1;
		for (int i = 0; i < spacePoints.size() - 1; i++) {
			if (spaceEnd - spaceStart <
			    spacePoints.get(i + 1).y - spacePoints.get(i).y) {
				spaceStart = spacePoints.get(i).y;
				spaceEnd = spacePoints.get(i + 1).y;
			}
		}

		while (spaceEnd - spaceStart > maxBridgeWidth(height()) + 1) {
			if (Random::Int(2) == 0) {
				spaceStart++;
			} else {
				spaceEnd--;
			}
		}

		spaceRect = spd::makeRef<Rect>(left + 1, spaceStart + 1, right, spaceEnd);

		const int bridgeX =
			Random::NormalIntRange(spaceRect->left + 1, spaceRect->right - 2);
		bridgeRect = spd::makeRef<Rect>(bridgeX, spaceRect->top, bridgeX + 1,
		                                spaceRect->bottom);
	}

	Painter::fill(level, *spaceRect, spaceTile());
	Painter::fill(level, *bridgeRect, bridgeTile());
}

// Java: RegionDecoBridgeRoom @Override protected int maxBridgeWidth(
//     int roomDimension) { return 1; } (:34-36)
int RegionDecoBridgeRoom::maxBridgeWidth(int roomDimension) {
	(void)roomDimension;
	return 1;
}

// Java: RegionDecoBridgeRoom @Override protected int spaceTile()
// { return Terrain.REGION_DECO_ALT; } (:38-40)
int RegionDecoBridgeRoom::spaceTile() {
	return Terrain::REGION_DECO_ALT;
}

// Java: RegionDecoBridgeRoom @Override protected int bridgeTile()
// { return Terrain.EMPTY_SP; } (:42-45)
int RegionDecoBridgeRoom::bridgeTile() {
	return Terrain::EMPTY_SP;
}

// -fno-rtti type test (Room.h): this class, the unported StandardBridgeRoom
// base it has in Java, and StandardRoom/Room.
bool RegionDecoBridgeRoom::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, JAVA_CLASS_NAME) == 0 ||
	       std::strcmp(javaClassName,
	                   "com.shatteredpixel.shatteredpixeldungeon.levels.rooms."
	                   "standard.StandardBridgeRoom") == 0 ||
	       StandardRoom::isInstanceOf(javaClassName);
}

const char* RegionDecoBridgeRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredRegionDecoBridgeRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
	"RegionDecoBridgeRoom",
	RegionDecoBridgeRoom);

}  // namespace

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
