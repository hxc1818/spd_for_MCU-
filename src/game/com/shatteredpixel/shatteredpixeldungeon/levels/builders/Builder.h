// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.builders.Builder
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/
//   builders/Builder.java (261 lines)
//
// WHAT THIS IS: the geometry half of level building -- findNeighbours(),
// findFreeSpace(), the angle helpers and placeRoom(), which places a room
// against a previous one along an angle, shrinking it to the free space and
// connecting it.
//
// REPRESENTATION DECISION -- room lists
//   Java passes ArrayList<Room> and returns the same list (or null). Rooms are
//   identity objects with graph links, so the port owns them with Ref<Room>
//   (RoomList) and returns bool: true == Java's non-null, false == Java's null.
//   Every builder in the Java tree returns the very list it was given, so the
//   return value carries only success/failure; the list is mutated in place.
//
// RNG ORDER: every draw is Java's, in Java's order. The one subtlety is
// findFreeSpace's `wDiff < hDiff || wDiff == hDiff && Random.Int(2) == 0`:
// the draw happens only when the widths tie.
#pragma once

#include <cstdint>

#include "compat/compat.h"
#include "compat/java_list.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/watabou/utils/PointF.h"
#include "game/com/watabou/utils/Rect.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
class Room;
}  // namespace rooms
namespace builders {

using spd::game::com::watabou::utils::Point;
using spd::game::com::watabou::utils::PointF;
using spd::game::com::watabou::utils::Rect;

// An owning list of the identity rooms the builder graph points at.
using RoomRef = spd::Ref<rooms::Room>;
using RoomList = spd::ArrayList<RoomRef>;

class Builder {
public:
	Builder() = default;
	virtual ~Builder() = default;

	// Java: public abstract ArrayList<Room> build(ArrayList<Room> rooms);
	// Returns false where Java returns null; the list is mutated either way.
	virtual bool build(RoomList& rooms) = 0;

protected:
	// Java: protected static void findNeighbours(ArrayList<Room> rooms)
	static void findNeighbours(RoomList& rooms);

	// Java: protected static Rect findFreeSpace(Point start,
	//         ArrayList<Room> collision, int maxSize)
	static Rect findFreeSpace(const Point& start, const RoomList& collision,
	                          int maxSize);

	// Java: protected static float angleBetweenRooms(Room from, Room to)
	static float angleBetweenRooms(rooms::Room& from, rooms::Room& to);

	// Java: protected static float angleBetweenPoints(PointF from, PointF to)
	static float angleBetweenPoints(const PointF& from, const PointF& to);

	// Java: protected static float placeRoom(ArrayList<Room> collision,
	//         Room prev, Room next, float angle)
	// Returns the exact angle between the centres, or -1 on failure.
	static float placeRoom(RoomList& collision, rooms::Room& prev,
	                       rooms::Room& next, float angle);
};

}  // namespace builders
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
