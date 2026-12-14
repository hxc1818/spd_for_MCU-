// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.builders.GridBuilder
// (SPN v4.0.3). See GridBuilder.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/builders/GridBuilder.h"

#include <algorithm>
#include <cstring>
#include <vector>

#include "compat/java_string.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace builders {

using spd::game::com::watabou::utils::Point;
using spd::game::com::watabou::utils::PointF;
using spd::game::com::watabou::utils::Random;
using spd::game::com::watabou::utils::Rect;
using spd::game::com::watabou::utils::SparseArray;
using rooms::Room;

int GridBuilder::ROOM_SIZE = 11;

// Java: private int getIdx(Point p) { return p.x + 1000*p.y + 100; }
int GridBuilder::getIdx(const Point& p) {
	return p.x + 1000 * p.y + 100;
}

// Java: private int getIdx(int x, int y) { return (x+100) + 1000*(y+100); }
int GridBuilder::getIdx(int x, int y) {
	return (x + 100) + 1000 * (y + 100);
}

bool GridBuilder::build(RoomList& rooms) {
	for (const RoomRef& r : rooms) {
		r->setEmpty();
	}

	Room* entrance = nullptr;
	Room* exit = nullptr;

	for (const RoomRef& r : rooms) {
		if (r->isEntrance()) {
			entrance = r.get();
		} else if (r->isExit()) {
			exit = r.get();
		}
	}

	if (entrance == nullptr) {
		// Java: entrance.forceSize -> NullPointerException.
		spd::throwJavaException("NullPointerException",
		                        "GridBuilder::build: no entrance room");
	}
	if (!entrance->forceSize(ROOM_SIZE, ROOM_SIZE)) {
		spd::throwJavaException("RuntimeException",
		                        "GridBuilder::build: rigid room sizes for now!");
	}
	entrance->setPos(0, 0);

	RoomList toPlace;

	// we try to interleave things so we get through a few normal rooms for
	// every special room
	RoomList multis;
	RoomList singles;
	for (const RoomRef& r : rooms) {
		if (r->maxConnections(Room::ALL) == 1) {
			singles.add(r);
		} else {
			multis.add(r);
		}
	}

	// we set a boundary based on the total number of rooms
	int maxWidth = 0;
	int maxHeight = 0;
	while (static_cast<float>(maxWidth * maxHeight) <
	       static_cast<float>(rooms.size()) * 1.25f) {
		if (maxWidth < maxHeight ||
		    (maxWidth == maxHeight && Random::Int(2) == 0)) {
			maxWidth++;
		} else {
			maxHeight++;
		}
	}

	std::vector<Room*> placed;

	if (!multis.isEmpty()) toPlace.add(multis.remove(0));
	if (!multis.isEmpty()) toPlace.add(multis.remove(0));
	while (!multis.isEmpty() || !singles.isEmpty()) {
		if (!multis.isEmpty()) toPlace.add(multis.remove(0));
		if (!multis.isEmpty()) toPlace.add(multis.remove(0));
		if (!multis.isEmpty()) toPlace.add(multis.remove(0));
		if (!singles.isEmpty()) toPlace.add(singles.remove(0));
	}

	// toPlace.remove(entrance) -- identity remove
	for (size_t i = 0; i < toPlace.vec().size(); i++) {
		if (toPlace.vec()[i].get() == entrance) {
			toPlace.remove(static_cast<int>(i));
			break;
		}
	}

	int entryX;
	int entryY;
	// always place entrance along the perimeter
	// (corners are intentionally a bit more likely)
	switch (Random::Int(4)) {
	case 0:
	default:
		entryX = 0;
		entryY = Random::Int(0, maxHeight);
		break;
	case 1:
		entryX = Random::Int(0, maxWidth);
		entryY = 0;
		break;
	case 2:
		entryX = maxWidth - 1;
		entryY = Random::Int(0, maxHeight);
		break;
	case 3:
		entryX = Random::Int(0, maxWidth);
		entryY = maxHeight - 1;
		break;
	}
	entrance->setPos(entryX * (ROOM_SIZE - 1), entryY * (ROOM_SIZE - 1));
	placed.push_back(entrance);

	// move the exit to the back
	if (exit != nullptr) {
		RoomRef toPlaceRoomRef;
		for (const RoomRef& rr : rooms) if (rr.get() == exit) toPlaceRoomRef = rr;
		if (toPlaceRoomRef == nullptr) {
			spd::throwJavaException("ConcurrentModificationException",
			                        "GridBuilder::build: exit not in rooms");
		}
		for (size_t i = 0; i < toPlace.vec().size(); i++) {
			if (toPlace.vec()[i].get() == exit) {
				toPlace.remove(static_cast<int>(i));
				break;
			}
		}
		toPlace.add(toPlaceRoomRef);
	}

	const PointF aimCenter(static_cast<float>(maxWidth) / 2.0f,
	                       static_cast<float>(maxHeight) / 2.0f);

	// use a sparse array to track room positions, with a mapping of
	// x + 1000*y = cell and an index offset of 100,100
	SparseArray<Room*> gridCells;
	gridCells.put(getIdx(entryX, entryY), entrance);
	int roomPlacementFailures = 0;
	while (!toPlace.isEmpty()) {
		const RoomRef r = toPlace.remove(0);
		int cellWidth = 1;
		int cellHeight = 1;
		// TODO this works on rigid multiples atm, would be nicer to buffer
		// rooms that don't work on that
		if (!r->forceSize(ROOM_SIZE, ROOM_SIZE)) {
			// tries larger width first, perhaps randomize that?
			if (!r->forceSize(2 * ROOM_SIZE - 1, 2 * ROOM_SIZE - 1)) {
				if (!r->forceSize(ROOM_SIZE, 2 * ROOM_SIZE - 1)) {
					if (!r->forceSize(2 * ROOM_SIZE - 1, ROOM_SIZE)) {
						spd::throwJavaException(
							"RuntimeException",
							"GridBuilder::build: rigid room sizes for now!");
					} else {
						cellWidth = 2;
						cellHeight = 1;
					}
				} else {
					cellWidth = 1;
					cellHeight = 2;
				}
			} else {
				cellWidth = cellHeight = 2;
			}
		}
		int tries = 0;
		do {
			r->neigbours.clear();
			tries++;
			if (tries > 100) {
				// can't place for now, put it back into the list
				toPlace.add(spd::Math::min(2, toPlace.size()), r);

				// if we're consistently failing to place a room, restart
				roomPlacementFailures++;
				if (roomPlacementFailures > 100) {
					return false;
				}
				break;
			}

			Room* n = nullptr;
			int nIdx = 0;
			// first two placed rooms always connect to the entrance.
			if (placed.size() < 3) {
				n = entrance;
				nIdx = getIdx(entryX, entryY);
			} else {
				const std::vector<int> keys = gridCells.keyArray();
				nIdx = keys[static_cast<size_t>(Random::Int(
					static_cast<int32_t>(keys.size())))];
				n = gridCells.get(nIdx, nullptr);
			}
			int rIdx = nIdx;
			const float xDiff = aimCenter.x - static_cast<float>((rIdx % 1000) - 100);
			const float yDiff = aimCenter.y - static_cast<float>((rIdx / 1000) - 100);
			const float dist = static_cast<float>(spd::Math::sqrt(
				spd::Math::pow(static_cast<double>(xDiff), 2.0) +
				spd::Math::pow(static_cast<double>(yDiff), 2.0)));
			// farther out from the center = more likely to pull to center
			// 67-100% chance to pull to center at 0-4 tiles of distance
			// also always go toward center on first room placement
			if (Random::Float(12.0f) < 8.0f + dist || placed.size() == 1) {
				if (spd::Math::abs(xDiff) >= spd::Math::abs(yDiff)) {
					if (xDiff > 0) {
						rIdx += 1;
					} else {
						rIdx -= 1;
					}
				} else {
					if (yDiff > 0) {
						rIdx += 1000;
					} else {
						rIdx -= 1000;
					}
				}
			} else {
				switch (Random::Int(4)) {
				case 0: rIdx += 1; break;
				case 1: rIdx -= 1000; break;
				case 2: rIdx -= 1; break;
				case 3: rIdx += 1000; break;
				}
			}
			// -100 to cancel offsets
			int x = (rIdx % 1000) - 100;
			int y = (rIdx / 1000) - 100;
			bool valid;

			// invalid if starting cell is outside max area
			// NOTE: Java checks maxHeight for x too; preserved.
			if (x < 0 || x >= maxHeight || y < 0 || y >= maxHeight) {
				valid = false;

				// invalid if starting cell is inside another room
			} else if (gridCells.containsKey(rIdx)) {
				valid = false;

				// more complex check for larger rooms, need to check all
				// cells they occupy
			} else if (cellWidth > 1 || cellHeight > 1) {
				Rect space = findFreeGridSpace(Point(x, y), gridCells,
				                               cellWidth, cellHeight);

				// 1x2 or 2x1 rooms have to fit entirely, larger ones are
				// allowed to stick out a bit
				if (cellWidth * cellHeight <= 2) {
					space.left = spd::Math::max(0, space.left);
					space.top = spd::Math::max(0, space.top);
					space.right = spd::Math::min(maxWidth - 1, space.right);
					space.bottom =
						spd::Math::min(maxHeight - 1, space.bottom);
				}

				// add 1 to width/height as it's inclusive
				const int excessWidth = (space.width() + 1) - cellWidth;
				const int excessHeight = (space.height() + 1) - cellHeight;
				valid = excessWidth >= 0 && excessHeight >= 0;
				if (valid) {
					// randomly place the room within available space.
					x = space.left + Random::Int(excessWidth + 1);
					y = space.top + Random::Int(excessHeight + 1);
					rIdx = getIdx(x, y);
				}
			} else {
				valid = true;
			}

			// two of the same kind of room cannot share a side
			if (valid) {
				r->setPos(x * (ROOM_SIZE - 1), y * (ROOM_SIZE - 1));
				for (Room* other : placed) {
					if (std::strcmp(other->javaClassName(),
					                r->javaClassName()) == 0) {
						const Rect i = r->intersect(*other);
						if (i.width() > 0 || i.height() > 0) {
							valid = false;
						}
					}
				}
			}

			if (valid) {
				if (r->connect(*n)) {
					placed.push_back(r.get());
					for (int i = 0; i < cellWidth; i++) {
						for (int j = 0; j < cellHeight; j++) {
							gridCells.put(rIdx + i + j * 1000, r.get());
						}
					}
				}
			}
		} while (std::find(placed.begin(), placed.end(), r.get()) == placed.end());
	}

	findNeighbours(rooms);

	for (const RoomRef& r : rooms) {
		for (Room* n : r->neigbours) {
			if (!n->connected.containsKey(r.get()) &&
			    Random::Float() < extraConnectionChance) {
				r->connect(*n);
			}
		}
	}

	return true;
}

// Java: public Rect findFreeGridSpace(Point start, SparseArray<Room> collision,
//                                      int maxWidth, int maxHeight)
Rect GridBuilder::findFreeGridSpace(const Point& start,
                                    const SparseArray<Room*>& collision,
                                    int maxWidth, int maxHeight) {
	Rect space(start.x, start.y, start.x, start.y);

	// expand one at a time in each direction, to prioritize a square shape
	bool expanded = true;
	while (expanded) {
		expanded = false;
		// left
		if (space.left > start.x - (maxWidth - 1)) {
			bool valid = true;
			for (int y = space.top; y <= space.bottom; y++) {
				if (collision.containsKey(getIdx(space.left - 1, y))) {
					valid = false;
					break;
				}
			}
			if (valid) {
				space.left--;
				expanded = true;
			}
		}
		// top
		if (space.top > start.y - (maxHeight - 1)) {
			bool valid = true;
			for (int x = space.left; x <= space.right; x++) {
				if (collision.containsKey(getIdx(x, space.top - 1))) {
					valid = false;
					break;
				}
			}
			if (valid) {
				space.top--;
				expanded = true;
			}
		}
		// right
		if (space.right < start.x + (maxWidth - 1)) {
			bool valid = true;
			for (int y = space.top; y <= space.bottom; y++) {
				if (collision.containsKey(getIdx(space.right + 1, y))) {
					valid = false;
					break;
				}
			}
			if (valid) {
				space.right++;
				expanded = true;
			}
		}
		// bottom
		if (space.bottom < start.y + (maxHeight - 1)) {
			bool valid = true;
			for (int x = space.left; x <= space.right; x++) {
				if (collision.containsKey(getIdx(x, space.bottom + 1))) {
					valid = false;
					break;
				}
			}
			if (valid) {
				space.bottom++;
				expanded = true;
			}
		}
	}

	return space;
}

}  // namespace builders
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
