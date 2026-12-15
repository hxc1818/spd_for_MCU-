// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.CavesFissureRoom
// (SPN v4.0.3). See CavesFissureRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/CavesFissureRoom.h"

#include <cmath>
#include <cstdint>

#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/watabou/utils/BArray.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Point.h"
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

using spd::game::com::watabou::utils::BoolArray;
using spd::game::com::watabou::utils::PathFinder;
using spd::game::com::watabou::utils::Point;
using spd::game::com::watabou::utils::PointF;
using spd::game::com::watabou::utils::Random;

using painters::Painter;

namespace {

// Java indexes level.map unchecked (ArrayIndexOutOfBoundsException there);
// a std::vector index would be undefined behaviour, so reproduce the throw.
int32_t mapAt(Level& level, int cell) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.map.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "CavesFissureRoom: map index %d (length %d)",
		                        cell, static_cast<int>(level.map.size()));
	}
	return level.map[static_cast<size_t>(cell)];
}

// Java's `(int)` cast on a float: truncate toward zero, saturate, NaN -> 0.
int toInt(float f) {
	return spd::Math::toInt(f);
}

}  // namespace

// Java: { setSizeCat(); } reached through the virtual sizeCatProbs() override;
// see the header.
CavesFissureRoom::CavesFissureRoom()
	: StandardRoom(StandardRoom::DeferSizeCat{}) {
	setSizeCat();
}

// Java: @Override public int minWidth() { return Math.max(7, super.minWidth()); }
// (:37-40)
int CavesFissureRoom::minWidth() const {
	return spd::Math::max(7, StandardRoom::minWidth());
}

// Java: @Override public int minHeight() (:42-45)
int CavesFissureRoom::minHeight() const {
	return spd::Math::max(7, StandardRoom::minHeight());
}

// Java: @Override public float[] sizeCatProbs() { return new float[]{9, 3, 1}; }
// (:47-50)
std::array<float, 3> CavesFissureRoom::sizeCatProbs() const {
	return {9.0f, 3.0f, 1.0f};
}

// Java: @Override public boolean canMerge(Level l, Room other, Point p,
//                                          int mergeTerrain) (:52-60)
bool CavesFissureRoom::canMerge(Level& l, Room& other, const Point& p,
                                int mergeTerrain) {
	if (mergeTerrain == Terrain::CHASM) {
		return true;
	} else {
		const int cell = l.pointToCell(pointInside(p, 1));
		return mapAt(l, cell) != Terrain::CHASM;
	}
}

// Java: @Override public boolean canPlaceItem(Point p, Level l) (:62-65)
bool CavesFissureRoom::canPlaceItem(const Point& p, Level& l) const {
	return StandardRoom::canPlaceItem(p, l) &&
	       mapAt(l, l.pointToCell(p)) != Terrain::EMPTY_SP;
}

// Java: @Override public boolean canPlaceCharacter(Point p, Level l) (:67-70)
bool CavesFissureRoom::canPlaceCharacter(const Point& p, Level& l) const {
	return StandardRoom::canPlaceCharacter(p, l) &&
	       mapAt(l, l.pointToCell(p)) != Terrain::EMPTY_SP;
}

// Java: @Override public void paint(Level level) (:72-241)
void CavesFissureRoom::paint(Level& level) {
	bool pathable = true;
	PathFinder::setMapSize(width() - 2, height() - 2);

	do {
		Painter::fill(level, *this, Terrain::WALL);
		Painter::fill(level, *this, 1, Terrain::EMPTY);

		for (const auto& entry : connected.entries()) {
			if (entry.value == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"CavesFissureRoom::paint(): connected room has no Door yet");
			}
			entry.value->set(Door::Type::REGULAR);
		}

		PointF centerF(this->center());
		centerF.x += 0.5f;
		centerF.y += 0.5f;

		// find the angle of each door from our center point
		spd::ArrayList<float> doorAngles;
		for (const auto& entry : connected.entries()) {
			const PointF doorCenter(static_cast<float>(entry.value->x) + 0.5f,
			                        static_cast<float>(entry.value->y) + 0.5f);
			float doorAngle = angleBetweenPoints(centerF, doorCenter);
			if (doorAngle < 0) doorAngle += 360.0f;
			doorAngles.add(doorAngle);
		}

		// generate angles for 2-4 fissure lines, they can't be too close to
		// doors or eachother
		spd::ArrayList<float> lineAngles;
		const int numLines = 1 + sizeFactor();
		for (int i = 0; i < numLines; i++) {
			int tries = 100;
			bool valid;
			do {
				valid = true;
				const float lineAngle = Random::Float(0, 360);
				for (float doorAngle : doorAngles) {
					float angleDiff = spd::Math::abs(lineAngle - doorAngle);
					if (angleDiff > 180.0f) angleDiff = 360.0f - angleDiff;
					if (angleDiff <=
					    (sizeCat == &SizeCategory::NORMAL ? 30.0f : 15.0f)) {
						valid = false;
						break;
					}
				}

				for (float existingLineAngle : lineAngles) {
					float angleDiff = spd::Math::abs(lineAngle - existingLineAngle);
					if (angleDiff > 180.0f) angleDiff = 360.0f - angleDiff;
					if (angleDiff <= (numLines == 2 ? 120.0f : 60.0f)) {
						valid = false;
						break;
					}
				}

				if (valid) {
					lineAngles.add(lineAngle);
				}

			} while (!valid && --tries > 0);
		}

		// just become an empty room if we can't make at least 2 lines
		if (lineAngles.size() < 2) {
			PathFinder::setMapSize(level.width(), level.height());
			return;
		}

		// fill in each fissure
		for (float lineAngle : lineAngles) {
			float dX = static_cast<float>(spd::Math::cos(
				static_cast<double>(lineAngle) / A - spd::Math::PI / 2.0));
			float dY = static_cast<float>(spd::Math::sin(
				static_cast<double>(lineAngle) / A - spd::Math::PI / 2.0));

			bool horizontal;
			if (spd::Math::abs(dX) >= spd::Math::abs(dY)) {
				horizontal = true;
				dY /= spd::Math::abs(dX);
				dX /= spd::Math::abs(dX);
			} else {
				horizontal = false;
				dX /= spd::Math::abs(dY);
				dY /= spd::Math::abs(dY);
			}

			PointF curr(centerF);
			int cell = toInt(curr.x) + toInt(curr.y) * level.width();
			Painter::set(level, cell, Terrain::CHASM);
			do {
				if (!horizontal) {
					if (mapAt(level, cell - 1) == Terrain::EMPTY &&
					    (std::fmod(curr.x, 1.0f) <= 0.5f ||
					     sizeCat == &SizeCategory::GIANT)) {
						Painter::set(level, cell - 1, Terrain::CHASM);
					}
					if (mapAt(level, cell) == Terrain::EMPTY) {
						Painter::set(level, cell, Terrain::CHASM);
					}
					if (mapAt(level, cell + 1) == Terrain::EMPTY &&
					    (std::fmod(curr.x, 1.0f) > 0.5f ||
					     sizeCat == &SizeCategory::GIANT)) {
						Painter::set(level, cell + 1, Terrain::CHASM);
					}
				} else {
					if (mapAt(level, cell - level.width()) == Terrain::EMPTY &&
					    (std::fmod(curr.y, 1.0f) <= 0.5f ||
					     sizeCat == &SizeCategory::GIANT)) {
						Painter::set(level, cell - level.width(), Terrain::CHASM);
					}
					if (mapAt(level, cell) == Terrain::EMPTY) {
						Painter::set(level, cell, Terrain::CHASM);
					}
					if (mapAt(level, cell + level.width()) == Terrain::EMPTY &&
					    (std::fmod(curr.y, 1.0f) > 0.5f ||
					     sizeCat == &SizeCategory::GIANT)) {
						Painter::set(level, cell + level.width(), Terrain::CHASM);
					}
				}

				curr.x += dX;
				curr.y += dY;
				cell = toInt(curr.x) + toInt(curr.y) * level.width();
			} while (mapAt(level, cell) == Terrain::EMPTY ||
			         mapAt(level, cell) == Terrain::CHASM);
		}

		// add chasm to the center in larger rooms
		if (lineAngles.size() >= 3) {
			if (sizeCat == &SizeCategory::GIANT) {
				Painter::fill(level, toInt(centerF.x) - 2, toInt(centerF.y) - 2, 5,
				              5, Terrain::CHASM);
			} else {
				Painter::fill(level, toInt(centerF.x) - 1, toInt(centerF.y) - 1, 3,
				              3, Terrain::CHASM);
			}
		}

		// draw bridges for the chasms
		if (lineAngles.size() == 2) {
			buildBridge(level, *Random::element(lineAngles.vec()), centerF, 1);
		} else {
			for (float angle : lineAngles) {
				buildBridge(level, angle, centerF, sizeFactor());
			}
		}

		int doorPoint = 0;
		for (const auto& entry : connected.entries()) {
			Painter::drawInside(level, *this, *entry.value, 1, Terrain::EMPTY);
			if (entry.value->x == left) {
				doorPoint = xyToRoomCoords(entry.value->x + 1, entry.value->y);
			} else if (entry.value->x == right) {
				doorPoint = xyToRoomCoords(entry.value->x - 1, entry.value->y);
			} else if (entry.value->y == top) {
				doorPoint = xyToRoomCoords(entry.value->x, entry.value->y + 1);
			} else if (entry.value->y == bottom) {
				doorPoint = xyToRoomCoords(entry.value->x, entry.value->y - 1);
			}
		}

		// ensures that there is always a path to any non-chasm tile
		pathable = true;
		BoolArray passable(PathFinder::distance.size(), 0);

		for (const Point& p : shrink().getPoints()) {
			const int i = xyToRoomCoords(p.x, p.y);
			if (i < 0 || static_cast<size_t>(i) >= passable.size()) {
				spd::throwJavaException(
					"ArrayIndexOutOfBoundsException",
					"CavesFissureRoom::paint(): passable index %d (length %d)", i,
					static_cast<int>(passable.size()));
			}
			passable[static_cast<size_t>(i)] =
				mapAt(level, level.pointToCell(p)) != Terrain::CHASM ? 1 : 0;
		}

		PathFinder::buildDistanceMap(doorPoint, passable);

		for (const Point& p : shrink().getPoints()) {
			const int i = xyToRoomCoords(p.x, p.y);
			if (i < 0 || static_cast<size_t>(i) >= passable.size()) {
				spd::throwJavaException(
					"ArrayIndexOutOfBoundsException",
					"CavesFissureRoom::paint(): passable index %d (length %d)", i,
					static_cast<int>(passable.size()));
			}
			if (passable[static_cast<size_t>(i)] &&
			    PathFinder::distance[static_cast<size_t>(i)] == INT32_MAX) {
				pathable = false;
				break;
			}
		}

	} while (!pathable);

	PathFinder::setMapSize(level.width(), level.height());
}

// Java: private void buildBridge(Level level, float fisssureAngle, PointF center,
//                                int centerMargin) (:243-308)
void CavesFissureRoom::buildBridge(Level& level, float fissureAngle,
                                   const PointF& center, int centerMargin) {
	const float dX = static_cast<float>(spd::Math::cos(
		static_cast<double>(fissureAngle) / A - spd::Math::PI / 2.0));
	const float dY = static_cast<float>(spd::Math::sin(
		static_cast<double>(fissureAngle) / A - spd::Math::PI / 2.0));

	const int edgemargin = 2;

	// horizontal bridge
	if (spd::Math::abs(dY) >= spd::Math::abs(dX)) {
		int Y;
		if (dY > 0) {
			Y = Random::IntRange(toInt(center.y) + centerMargin,
			                     bottom - edgemargin);
		} else {
			Y = Random::IntRange(top + edgemargin,
			                     toInt(center.y) - centerMargin);
		}

		bool foundChasm = false;
		if (dX <= 0) {
			for (int X = left + 1; X <= right - 1; X++) {
				const int cell = X + Y * level.width();
				if (mapAt(level, cell) == Terrain::CHASM) {
					foundChasm = true;
					Painter::set(level, cell, Terrain::EMPTY_SP);
				} else if (foundChasm) {
					break;
				}
			}
		} else {
			for (int X = right - 1; X >= left + 1; X--) {
				const int cell = X + Y * level.width();
				if (mapAt(level, cell) == Terrain::CHASM) {
					foundChasm = true;
					Painter::set(level, cell, Terrain::EMPTY_SP);
				} else if (foundChasm) {
					break;
				}
			}
		}

		// vertical bridge
	} else {
		int X;
		if (dX > 0) {
			X = Random::IntRange(toInt(center.x) + centerMargin,
			                     right - edgemargin);
		} else {
			X = Random::IntRange(left + edgemargin,
			                     toInt(center.x) - centerMargin);
		}

		bool foundChasm = false;
		if (dY <= 0) {
			for (int Y = top + 1; Y <= bottom - 1; Y++) {
				const int cell = X + Y * level.width();
				if (mapAt(level, cell) == Terrain::CHASM) {
					foundChasm = true;
					Painter::set(level, cell, Terrain::EMPTY_SP);
				} else if (foundChasm) {
					break;
				}
			}
		} else {
			for (int Y = bottom - 1; Y >= top + 1; Y--) {
				const int cell = X + Y * level.width();
				if (mapAt(level, cell) == Terrain::CHASM) {
					foundChasm = true;
					Painter::set(level, cell, Terrain::EMPTY_SP);
				} else if (foundChasm) {
					break;
				}
			}
		}
	}
}

// Java: protected static float angleBetweenPoints(PointF from, PointF to)
// (:312-318)
float CavesFissureRoom::angleBetweenPoints(const PointF& from,
                                           const PointF& to) {
	// Java: double m = (to.y - from.y)/(to.x - from.x);
	// The subtraction/division are FLOAT, then the result widens to double.
	const float mf = (to.y - from.y) / (to.x - from.x);
	const double m = static_cast<double>(mf);

	const float angle = static_cast<float>(
		A * (spd::Math::atan(m) + spd::Math::PI / 2.0));
	float result = angle;
	if (from.x > to.x) result -= 180.0f;
	return result;
}

// Java: protected int xyToRoomCoords(int x, int y) (:320-322)
int CavesFissureRoom::xyToRoomCoords(int x, int y) const {
	return (x - left - 1) + ((y - top - 1) * (width() - 2));
}

const char* CavesFissureRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

namespace {

const bool kRegisteredCavesFissureRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
	"CavesFissureRoom",
	CavesFissureRoom);

}  // namespace

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
