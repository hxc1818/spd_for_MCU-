// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.builders.Builder
// (SPN v4.0.3). See Builder.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/builders/Builder.h"

#include <climits>
#include <cstdint>

#include "compat/java_string.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"
#include "game/com/watabou/utils/GameMath.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace builders {

using spd::game::com::watabou::utils::GameMath;
using spd::game::com::watabou::utils::Random;
using rooms::Room;

namespace {

// Java int arithmetic wraps; C++ signed overflow is UB.
int32_t wrapAdd(int32_t a, int32_t b) {
	return static_cast<int32_t>(static_cast<uint32_t>(a) +
	                            static_cast<uint32_t>(b));
}
int32_t wrapSub(int32_t a, int32_t b) {
	return static_cast<int32_t>(static_cast<uint32_t>(a) -
	                            static_cast<uint32_t>(b));
}
int32_t wrapMul(int32_t a, int32_t b) {
	return static_cast<int32_t>(static_cast<uint32_t>(a) *
	                            static_cast<uint32_t>(b));
}

// Java (int) of a long takes the low 32 bits.
int32_t longToInt(int64_t v) {
	return static_cast<int32_t>(static_cast<uint32_t>(
		static_cast<uint64_t>(v) & 0xFFFFFFFFULL));
}

// Java: (from.left + from.right) / 2f -- int add (wrapping), then float
// divide.
float centerOf(int a, int b) {
	return static_cast<float>(wrapAdd(a, b)) / 2.0f;
}

// The double constant A = 180 / Math.PI (Builder.java:146).
const double kA = 180.0 / spd::Math::PI;

}  // namespace

// Java: protected static void findNeighbours(ArrayList<Room> rooms)
// (:43-50)
void Builder::findNeighbours(RoomList& rooms) {
	const std::vector<RoomRef>& ra = rooms.vec();
	for (size_t i = 0; i + 1 < ra.size(); i++) {
		for (size_t j = i + 1; j < ra.size(); j++) {
			ra[i]->addNeigbour(*ra[j]);
		}
	}
}

// Java: protected static Rect findFreeSpace(Point start,
//         ArrayList<Room> collision, int maxSize) (:53-144)
Rect Builder::findFreeSpace(const Point& start, const RoomList& collision,
                            int maxSize) {
	Rect space(wrapSub(start.x, maxSize), wrapSub(start.y, maxSize),
	           wrapAdd(start.x, maxSize), wrapAdd(start.y, maxSize));

	// shallow copy
	RoomList colliding = collision;

	do {
		// remove empty rooms and any rooms we aren't currently overlapping
		for (size_t i = 0; i < colliding.vec().size();) {
			Room& room = *colliding.vec()[i];
			// if not colliding
			if (room.isEmpty() ||
			    spd::Math::max(space.left, room.left) >=
				    spd::Math::min(space.right, room.right) ||
			    spd::Math::max(space.top, room.top) >=
				    spd::Math::min(space.bottom, room.bottom)) {
				colliding.vec().erase(colliding.vec().begin() +
				                      static_cast<long>(i));
			} else {
				i++;
			}
		}

		// iterate through all rooms we are overlapping, and find the closest
		// one to the start
		Room* closestRoom = nullptr;
		float closestDiff = static_cast<float>(INT_MAX);
		Point curDiff;
		for (const RoomRef& curRef : colliding) {
			Room& curRoom = *curRef;
			curDiff.x = curDiff.y = 0;
			bool inside = true;

			if (start.x <= curRoom.left) {
				inside = false;
				curDiff.x = wrapSub(curRoom.left, start.x);
			} else if (start.x >= curRoom.right) {
				inside = false;
				curDiff.x = wrapSub(start.x, curRoom.right);
			}

			if (start.y <= curRoom.top) {
				inside = false;
				curDiff.y = wrapSub(curRoom.top, start.y);
			} else if (start.y >= curRoom.bottom) {
				inside = false;
				curDiff.y = wrapSub(start.y, curRoom.bottom);
			}

			// start point is inside of room, return empty space
			if (inside) {
				space.set(start.x, start.y, start.x, start.y);
				return space;
			}

			if (curDiff.length() < closestDiff) {
				closestDiff = curDiff.length();
				closestRoom = &curRoom;
			}
		}

		int32_t wDiff;
		int32_t hDiff;
		if (closestRoom != nullptr) {
			wDiff = INT32_MAX;
			if (closestRoom->left >= start.x) {
				wDiff = wrapMul(
					wrapSub(space.right, closestRoom->left),
					wrapAdd(space.height(), 1));
			} else if (closestRoom->right <= start.x) {
				wDiff = wrapMul(
					wrapSub(closestRoom->right, space.left),
					wrapAdd(space.height(), 1));
			}

			hDiff = INT32_MAX;
			if (closestRoom->top >= start.y) {
				hDiff = wrapMul(
					wrapSub(space.bottom, closestRoom->top),
					wrapAdd(space.width(), 1));
			} else if (closestRoom->bottom <= start.y) {
				hDiff = wrapMul(
					wrapSub(closestRoom->bottom, space.top),
					wrapAdd(space.width(), 1));
			}

			// reduce by as little as possible to resolve the collision
			if (wDiff < hDiff || (wDiff == hDiff && Random::Int(2) == 0)) {
				if (closestRoom->left >= start.x &&
				    closestRoom->left < space.right) {
					space.right = closestRoom->left;
				}
				if (closestRoom->right <= start.x &&
				    closestRoom->right > space.left) {
					space.left = closestRoom->right;
				}
			} else {
				if (closestRoom->top >= start.y &&
				    closestRoom->top < space.bottom) {
					space.bottom = closestRoom->top;
				}
				if (closestRoom->bottom <= start.y &&
				    closestRoom->bottom > space.top) {
					space.top = closestRoom->bottom;
				}
			}

			// colliding.remove(closestRoom) -- identity for rooms
			for (size_t i = 0; i < colliding.vec().size(); i++) {
				if (colliding.vec()[i].get() == closestRoom) {
					colliding.vec().erase(colliding.vec().begin() +
					                      static_cast<long>(i));
					break;
				}
			}
		} else {
			colliding.clear();
		}

		// loop until we are no longer colliding with any rooms
	} while (!colliding.isEmpty());

	return space;
}

// Java: protected static float angleBetweenRooms( Room from, Room to)
// (:149-153)
float Builder::angleBetweenRooms(Room& from, Room& to) {
	const PointF fromCenter(centerOf(from.left, from.right),
	                        centerOf(from.top, from.bottom));
	const PointF toCenter(centerOf(to.left, to.right),
	                      centerOf(to.top, to.bottom));
	return angleBetweenPoints(fromCenter, toCenter);
}

// Java: protected static float angleBetweenPoints( PointF from, PointF to )
// (:155-161)
float Builder::angleBetweenPoints(const PointF& from, const PointF& to) {
	const double m = (static_cast<double>(to.y) - static_cast<double>(from.y)) /
	                 (static_cast<double>(to.x) - static_cast<double>(from.x));

	float angle = static_cast<float>(
		kA * (spd::Math::atan(m) + spd::Math::PI / 2.0));
	if (from.x > to.x) angle -= 180.0f;
	return angle;
}

// Java: protected static float placeRoom( ArrayList<Room> collision,
//         Room prev, Room next, float angle) (:167-260)
float Builder::placeRoom(RoomList& collision, Room& prev, Room& next,
                         float angle) {
	// wrap angle around to always be [0-360)
	angle = std::fmod(angle, 360.0f);
	if (angle < 0) {
		angle += 360.0f;
	}

	const PointF prevCenter(centerOf(prev.left, prev.right),
	                        centerOf(prev.top, prev.bottom));

	// calculating using y = mx+b, straight line formula
	const double m =
		spd::Math::tan(static_cast<double>(angle) / kA + spd::Math::PI / 2.0);
	const double b = static_cast<double>(prevCenter.y) -
	                 m * static_cast<double>(prevCenter.x);

	// using the line equation, we find the point along the prev room where
	// the line exists
	Point start;
	int direction;
	if (spd::Math::abs(m) >= 1) {
		if (angle < 90 || angle > 270) {
			direction = Room::TOP;
			start = Point(longToInt(spd::Math::round(
				              (static_cast<double>(prev.top) - b) / m)),
			              prev.top);
		} else {
			direction = Room::BOTTOM;
			start = Point(longToInt(spd::Math::round(
				              (static_cast<double>(prev.bottom) - b) / m)),
			              prev.bottom);
		}
	} else {
		if (angle < 180) {
			direction = Room::RIGHT;
			start = Point(prev.right,
			              longToInt(spd::Math::round(
				              m * static_cast<double>(prev.right) + b)));
		} else {
			direction = Room::LEFT;
			start = Point(prev.left,
			              longToInt(spd::Math::round(
				              m * static_cast<double>(prev.left) + b)));
		}
	}

	// cap it to a valid connection point for most rooms
	if (direction == Room::TOP || direction == Room::BOTTOM) {
		start.x = spd::Math::toInt(GameMath::gate(
			static_cast<float>(wrapAdd(prev.left, 1)),
			static_cast<float>(start.x),
			static_cast<float>(wrapSub(prev.right, 1))));
	} else {
		start.y = spd::Math::toInt(GameMath::gate(
			static_cast<float>(wrapAdd(prev.top, 1)),
			static_cast<float>(start.y),
			static_cast<float>(wrapSub(prev.bottom, 1))));
	}

	// space checking
	Rect space = findFreeSpace(
		start, collision, spd::Math::max(next.maxWidth(), next.maxHeight()));
	if (!next.setSizeWithLimit(wrapAdd(space.width(), 1),
	                           wrapAdd(space.height(), 1))) {
		return -1.0f;
	}

	// find the ideal center for this new room using the line equation and
	// known dimensions
	PointF targetCenter;
	if (direction == Room::TOP) {
		targetCenter.y = static_cast<float>(prev.top) -
		                 static_cast<float>(next.height() - 1) / 2.0f;
		targetCenter.x = static_cast<float>(
			(static_cast<double>(targetCenter.y) - b) / m);
		next.setPos(
			spd::Math::round(targetCenter.x -
			                 static_cast<float>(next.width() - 1) / 2.0f),
			wrapSub(prev.top, next.height() - 1));
	} else if (direction == Room::BOTTOM) {
		targetCenter.y = static_cast<float>(prev.bottom) +
		                 static_cast<float>(next.height() - 1) / 2.0f;
		targetCenter.x = static_cast<float>(
			(static_cast<double>(targetCenter.y) - b) / m);
		next.setPos(
			spd::Math::round(targetCenter.x -
			                 static_cast<float>(next.width() - 1) / 2.0f),
			prev.bottom);
	} else if (direction == Room::RIGHT) {
		targetCenter.x = static_cast<float>(prev.right) +
		                 static_cast<float>(next.width() - 1) / 2.0f;
		targetCenter.y = static_cast<float>(
			m * static_cast<double>(targetCenter.x) + b);
		next.setPos(
			prev.right,
			spd::Math::round(targetCenter.y -
			                 static_cast<float>(next.height() - 1) / 2.0f));
	} else if (direction == Room::LEFT) {
		targetCenter.x = static_cast<float>(prev.left) -
		                 static_cast<float>(next.width() - 1) / 2.0f;
		targetCenter.y = static_cast<float>(
			m * static_cast<double>(targetCenter.x) + b);
		next.setPos(
			wrapSub(prev.left, next.width() - 1),
			spd::Math::round(targetCenter.y -
			                 static_cast<float>(next.height() - 1) / 2.0f));
	}

	// perform connection bounds and target checking, move the room if
	// necessary
	if (direction == Room::TOP || direction == Room::BOTTOM) {
		if (next.right < wrapAdd(prev.left, 2)) {
			next.shift(wrapSub(wrapAdd(prev.left, 2), next.right), 0);
		} else if (next.left > wrapSub(prev.right, 2)) {
			next.shift(wrapSub(wrapSub(prev.right, 2), next.left), 0);
		}

		if (next.right > space.right) {
			next.shift(wrapSub(space.right, next.right), 0);
		} else if (next.left < space.left) {
			next.shift(wrapSub(space.left, next.left), 0);
		}
	} else {
		if (next.bottom < wrapAdd(prev.top, 2)) {
			next.shift(0, wrapSub(wrapAdd(prev.top, 2), next.bottom));
		} else if (next.top > wrapSub(prev.bottom, 2)) {
			next.shift(0, wrapSub(wrapSub(prev.bottom, 2), next.top));
		}

		if (next.bottom > space.bottom) {
			next.shift(0, wrapSub(space.bottom, next.bottom));
		} else if (next.top < space.top) {
			next.shift(0, wrapSub(space.top, next.top));
		}
	}

	// attempt to connect, return the result angle if successful.
	if (next.connect(prev)) {
		return angleBetweenRooms(prev, next);
	} else {
		return -1.0f;
	}
}

}  // namespace builders
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
