// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.HallwayRoom
// (SPN v4.0.3). See HallwayRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/HallwayRoom.h"

#include <cmath>
#include <cstring>

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/watabou/utils/GameMath.h"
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
using spd::game::com::watabou::utils::Point;
using spd::game::com::watabou::utils::PointF;
using spd::game::com::watabou::utils::Random;
using spd::game::com::watabou::utils::Rect;

using painters::Painter;

// Java: @Override public int minWidth() { return Math.max(5, super.minWidth()); }
// (:37-40)
int HallwayRoom::minWidth() const {
	return spd::Math::max(5, StandardRoom::minWidth());
}

// Java: @Override public int minHeight() (:42-45)
int HallwayRoom::minHeight() const {
	return spd::Math::max(5, StandardRoom::minHeight());
}

// Java: @Override public boolean canMerge(Level l, Room other, Point p,
//                                          int mergeTerrain) (:47-50)
bool HallwayRoom::canMerge(Level& l, Room& other, const Point& p,
                           int mergeTerrain) {
	return other.isInstanceOf(HallwayRoom::JAVA_CLASS_NAME) &&
	       StandardRoom::canMerge(l, other, p, mergeTerrain);
}

// Java: @Override public void merge(Level l, Room other, Rect merge,
//                                    int mergeTerrain) (:52-56)
void HallwayRoom::merge(Level& l, Room& other, const Rect& merge,
                        int mergeTerrain) {
	Room::merge(l, other, merge, mergeTerrain);
	const spd::Ref<Door> door = connected.get(&other);
	if (door == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"HallwayRoom::merge(): connected room has no Door yet");
	}
	Painter::set(l, *door, Terrain::EMPTY_SP);
}

// Java: @Override public void paint(Level level) (:58-127)
void HallwayRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::EMPTY);

	const Rect c = getConnectionSpace();

	for (const auto& entry : connected.entries()) {
		if (entry.value == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"HallwayRoom::paint(): connected room has no Door yet");
		}
		Door& door = *entry.value;

		Point start(door.x, door.y);

		if (start.x == left) start.x++;
		else if (start.y == top) start.y++;
		else if (start.x == right) start.x--;
		else if (start.y == bottom) start.y--;

		int rightShift;
		int downShift;

		if (start.x < c.left) rightShift = c.left - start.x;
		else if (start.x > c.right) rightShift = c.right - start.x;
		else rightShift = 0;

		if (start.y < c.top) downShift = c.top - start.y;
		else if (start.y > c.bottom) downShift = c.bottom - start.y;
		else downShift = 0;

		Point mid;
		Point end;

		// always goes inward first
		if (door.x == left || door.x == right) {
			mid.set(start.x + rightShift, start.y);
			end.set(mid.x, mid.y + downShift);
		} else {
			mid.set(start.x, start.y + downShift);
			end.set(mid.x + rightShift, mid.y);
		}

		Painter::drawLine(level, start, mid, Terrain::EMPTY_SP);
		Painter::drawLine(level, mid, end, Terrain::EMPTY_SP);
	}

	Painter::fill(level, c.left, c.top, 3, 3, Terrain::EMPTY_SP);
	// Java: Carpet carpet = new Carpet(); carpet.setRect(...);
	//       carpet.overrideTile(...); level.customTiles.add(carpet);
	// Carpet is an unported pure-visual CustomTilemap; the terrain below is
	// the real level state and is painted exactly as Java does (see the
	// header).
	if (isEntrance()) {
		Painter::fill(level, c.left + 1, c.top + 1, 1, 1, Terrain::ENTRANCE_SP);
	} else if (isExit()) {
		Painter::fill(level, c.left + 1, c.top + 1, 1, 1, Terrain::EXIT);
	} else if (Random::Int(2) == 0) {
		Painter::fill(level, c.left + 1, c.top + 1, 1, 1, Terrain::STATUE_SP);
	} else {
		Painter::fill(level, c.left + 1, c.top + 1, 1, 1, Terrain::REGION_DECO_ALT);
	}

	for (const auto& entry : connected.entries()) {
		if (entry.value == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"HallwayRoom::paint(): connected room has no Door yet");
		}
		entry.value->set(Door::Type::REGULAR);
	}
}

// Java: protected Rect getConnectionSpace() (:131-138)
// returns the space which all doors must connect to (usually 1 cell, but can
// be more). Note that, like rooms, this space is inclusive to its right and
// bottom sides.
Rect HallwayRoom::getConnectionSpace() {
	Point c = center();

	// Java: c.x = (int) GameMath.gate(left + 2, c.x, right - 2);
	c.x = spd::Math::toInt(GameMath::gate(static_cast<float>(left + 2),
	                                     static_cast<float>(c.x),
	                                     static_cast<float>(right - 2)));
	c.y = spd::Math::toInt(GameMath::gate(static_cast<float>(top + 2),
	                                     static_cast<float>(c.y),
	                                     static_cast<float>(bottom - 2)));

	return Rect(c.x - 1, c.y - 1, c.x + 1, c.y + 1);
}

// Java: protected final Point getDoorCenter() (:141-156)
// returns a point equidistant from all doors this room has
Point HallwayRoom::getDoorCenter() {
	PointF doorCenter(0, 0);

	for (const auto& entry : connected.entries()) {
		if (entry.value == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"HallwayRoom::getDoorCenter(): connected room has no Door yet");
		}
		doorCenter.x += static_cast<float>(entry.value->x);
		doorCenter.y += static_cast<float>(entry.value->y);
	}

	if (connected.size() == 0) {
		spd::throwJavaException("ArithmeticException",
		                        "HallwayRoom::getDoorCenter(): no doors");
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

// Java's `instanceof HallwayRoom`: answer for this class and its bases.
bool HallwayRoom::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, JAVA_CLASS_NAME) == 0 ||
	       StandardRoom::isInstanceOf(javaClassName);
}

const char* HallwayRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

namespace {

const bool kRegisteredHallwayRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
	"HallwayRoom",
	HallwayRoom);

}  // namespace

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
