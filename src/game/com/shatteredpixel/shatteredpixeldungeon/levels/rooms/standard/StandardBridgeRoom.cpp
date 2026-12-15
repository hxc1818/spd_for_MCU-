// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.
// StandardBridgeRoom (SPN v4.0.3). See StandardBridgeRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/StandardBridgeRoom.h"

#include <cstdint>

#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_math.h"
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

// Java map[...] throws on a bad index; C++ vector[] would be UB.
int32_t& mapAt(Level& level, int cell) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.map.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "StandardBridgeRoom: map index %d, map %d",
		                        cell, static_cast<int>(level.map.size()));
	}
	return level.map[static_cast<size_t>(cell)];
}

}  // namespace

// Java: @Override public int minWidth() { return Math.max(5, super.minWidth()); }
// (:39-41)
int StandardBridgeRoom::minWidth() const {
	return spd::Math::max(5, StandardRoom::minWidth());
}

// Java: @Override public int minHeight() (:44-46)
int StandardBridgeRoom::minHeight() const {
	return spd::Math::max(5, StandardRoom::minHeight());
}

// Java: @Override public boolean canMerge(Level l, Room other, Point p,
//                                          int mergeTerrain) (:49-52)
bool StandardBridgeRoom::canMerge(Level& l, Room& other, const Point& p,
                                  int mergeTerrain) {
	(void)other;
	(void)mergeTerrain;
	const int cell = l.pointToCell(pointInside(p, 1));
	return mapAt(l, cell) != spaceTile();
}

// Java: @Override public boolean canPlaceItem(Point p, Level l) (:55-57)
bool StandardBridgeRoom::canPlaceItem(const Point& p, Level& l) const {
	return Room::canPlaceItem(p, l) &&
	       (!spaceRect.has_value() || !spaceRect->inside(p));
}

// Java: @Override public boolean canPlaceCharacter(Point p, Level l) (:60-62)
bool StandardBridgeRoom::canPlaceCharacter(const Point& p, Level& l) const {
	return Room::canPlaceCharacter(p, l) &&
	       (!spaceRect.has_value() || !spaceRect->inside(p));
}

// Java: @Override public void paint(Level level) (:69-174)
void StandardBridgeRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::EMPTY);

	// prefer to place the bridge space to segment the most doors, or the most
	// space in the room
	int doorsXY = 0;
	for (const auto& entry : connected.entries()) {
		if (entry.value == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"StandardBridgeRoom::paint(): connected room has no Door yet");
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
		// Java keeps a Point list and stable-sorts it by x; only .x is read
		// afterwards, and a stable sort of the coordinate values yields
		// exactly the same sequence. Sorting ints also avoids the deprecated
		// implicit copy-assignment of Point that the sort's swaps would use.
		spd::ArrayList<int> spaceCoords;
		for (const auto& entry : connected.entries()) {
			if (entry.value == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"StandardBridgeRoom::paint(): connected room has no Door "
					"yet");
			}
			if (entry.value->y == top || entry.value->y == bottom) {
				spaceCoords.add(entry.value->x);
			}
		}

		// add fake doors for very left/right
		spaceCoords.add(left + 1);
		spaceCoords.add(right - 1);

		spaceCoords.sort();

		int spaceStart = -1;
		int spaceEnd = -1;
		for (int i = 0; i < spaceCoords.size() - 1; i++) {
			if (spaceEnd - spaceStart <
			    spaceCoords.get(i + 1) - spaceCoords.get(i)) {
				spaceStart = spaceCoords.get(i);
				spaceEnd = spaceCoords.get(i + 1);
			}
		}

		while (spaceEnd - spaceStart > maxBridgeWidth(width()) + 1) {
			if (Random::Int(2) == 0) {
				spaceStart++;
			} else {
				spaceEnd--;
			}
		}

		spaceRect.emplace(spaceStart + 1, top + 1, spaceEnd, bottom);

		const int bridgeY =
			Random::NormalIntRange(spaceRect->top + 1, spaceRect->bottom - 2);
		bridgeRect.emplace(spaceRect->left, bridgeY, spaceRect->right,
		                   bridgeY + 1);

	} else {

		// Same coordinate-only stable sort as above, on y.
		spd::ArrayList<int> spaceCoords;
		for (const auto& entry : connected.entries()) {
			if (entry.value == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"StandardBridgeRoom::paint(): connected room has no Door "
					"yet");
			}
			if (entry.value->x == left || entry.value->x == right) {
				spaceCoords.add(entry.value->y);
			}
		}

		// add fake doors for very top/bottom
		spaceCoords.add(top + 1);
		spaceCoords.add(bottom - 1);

		spaceCoords.sort();

		int spaceStart = -1;
		int spaceEnd = -1;
		for (int i = 0; i < spaceCoords.size() - 1; i++) {
			if (spaceEnd - spaceStart <
			    spaceCoords.get(i + 1) - spaceCoords.get(i)) {
				spaceStart = spaceCoords.get(i);
				spaceEnd = spaceCoords.get(i + 1);
			}
		}

		while (spaceEnd - spaceStart > maxBridgeWidth(height()) + 1) {
			if (Random::Int(2) == 0) {
				spaceStart++;
			} else {
				spaceEnd--;
			}
		}

		spaceRect.emplace(left + 1, spaceStart + 1, right, spaceEnd);

		const int bridgeX =
			Random::NormalIntRange(spaceRect->left + 1, spaceRect->right - 2);
		bridgeRect.emplace(bridgeX, spaceRect->top, bridgeX + 1,
		                   spaceRect->bottom);
	}

	// The fields are Rect-typed in Java, so these are the Rect overloads.
	Painter::fill(level, *spaceRect, spaceTile());
	Painter::fill(level, *bridgeRect, bridgeTile());
}

// Java: protected int bridgeTile() { return Terrain.EMPTY_SP; } (:181-183)
int StandardBridgeRoom::bridgeTile() {
	return Terrain::EMPTY_SP;
}

const char* StandardBridgeRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
