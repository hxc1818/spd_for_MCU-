// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.painters.CavesPainter
// (SPN v4.0.3). See CavesPainter.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/CavesPainter.h"

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/StandardRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTileSheet.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace painters {

using spd::game::com::watabou::utils::Point;
using spd::game::com::watabou::utils::Random;
using rooms::standard::StandardRoom;
using tiles::DungeonTileSheet;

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

// Java int[] access: out of range is ArrayIndexOutOfBoundsException, not UB.
int32_t& mapAt(std::vector<int32_t>& map, int32_t cell) {
	if (cell < 0 || static_cast<size_t>(cell) >= map.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "CavesPainter: map cell %d, map %d", cell,
		                        static_cast<int>(map.size()));
	}
	return map[static_cast<size_t>(cell)];
}

// Java: Terrain.flags[terrain] -- int[256], so out of range throws.
int32_t terrainFlags(int32_t terrain) {
	if (terrain < 0 ||
	    static_cast<size_t>(terrain) >= Terrain::flags.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "CavesPainter: terrain %d outside "
		                        "Terrain.flags[256]",
		                        terrain);
	}
	return Terrain::flags[static_cast<size_t>(terrain)];
}

// Java: room.connected.containsValue(Point) -- the Door values are compared
// with Point.equals, not by reference.
bool containsDoorAt(rooms::Room& room, const Point& p) {
	for (const spd::Ref<rooms::Room::Door>& door : room.connected.values()) {
		if (door != nullptr && door->equals(p)) return true;
	}
	return false;
}

constexpr const char* kBlacksmithRoom =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest."
	"BlacksmithRoom";

}  // namespace

// Java: @Override protected void decorate(Level level, ArrayList<Room> rooms)
// (:36-133)
void CavesPainter::decorate(Level& level, spd::ArrayList<Room*>& rooms) {
	const int w = level.width();
	const int l = level.length();
	std::vector<int32_t>& map = level.map;

	for (Room* r : rooms) {
		for (Room* n : r->neigbours) {
			if (!r->connected.containsKey(n)) {
				mergeRooms(level, *r, *n, nullptr,
				           Random::Int(3) == 0 ? Terrain::REGION_DECO
				                              : Terrain::CHASM);
			}
		}
	}

	for (Room* room : rooms) {
		if (!room->isInstanceOf(StandardRoom::JAVA_CLASS_NAME) ||
		    room->isInstanceOf(kBlacksmithRoom)) {
			continue;
		}

		if (room->width() <= 4 || room->height() <= 4) {
			continue;
		}

		// Java: room.square() is Rect.square(), which calls the VIRTUAL
		// width()/height() and therefore Room's inclusive size. In C++,
		// Rect::square() is non-virtual and would use the exclusive edges, so
		// the product is written out with Room's size explicitly.
		const int s = wrapMul(room->width(), room->height());

		// for each corner, we have a chance to fill based on room size
		// but not if filling that corner replaces solid terrain, blocks a
		// connection, or places a visible trap next to a wall
		if (Random::Int(s) > 8) {
			const int corner = wrapAdd(wrapAdd(room->left, 1),
			                           wrapMul(wrapAdd(room->top, 1), w));
			if ((terrainFlags(mapAt(map, corner)) & Terrain::SOLID) == 0 &&
			    mapAt(map, wrapSub(corner, 1)) == Terrain::WALL &&
			    !containsDoorAt(*room, level.cellToPoint(wrapSub(corner, 1))) &&
			    mapAt(map, wrapSub(corner, w)) == Terrain::WALL &&
			    !containsDoorAt(*room, level.cellToPoint(wrapSub(corner, w))) &&
			    mapAt(map, wrapAdd(corner, 1)) != Terrain::TRAP &&
			    mapAt(map, wrapAdd(corner, w)) != Terrain::TRAP) {
				mapAt(map, corner) = Terrain::WALL;
				level.traps.remove(corner);
			}
		}

		if (Random::Int(s) > 8) {
			const int corner = wrapAdd(wrapSub(room->right, 1),
			                           wrapMul(wrapAdd(room->top, 1), w));
			if ((terrainFlags(mapAt(map, corner)) & Terrain::SOLID) == 0 &&
			    mapAt(map, wrapAdd(corner, 1)) == Terrain::WALL &&
			    !containsDoorAt(*room, level.cellToPoint(wrapAdd(corner, 1))) &&
			    mapAt(map, wrapSub(corner, w)) == Terrain::WALL &&
			    !containsDoorAt(*room, level.cellToPoint(wrapSub(corner, w))) &&
			    mapAt(map, wrapSub(corner, 1)) != Terrain::TRAP &&
			    mapAt(map, wrapAdd(corner, w)) != Terrain::TRAP) {
				mapAt(map, corner) = Terrain::WALL;
				level.traps.remove(corner);
			}
		}

		if (Random::Int(s) > 8) {
			const int corner = wrapAdd(wrapAdd(room->left, 1),
			                           wrapMul(wrapSub(room->bottom, 1), w));
			if ((terrainFlags(mapAt(map, corner)) & Terrain::SOLID) == 0 &&
			    mapAt(map, wrapSub(corner, 1)) == Terrain::WALL &&
			    !containsDoorAt(*room, level.cellToPoint(wrapSub(corner, 1))) &&
			    mapAt(map, wrapAdd(corner, w)) == Terrain::WALL &&
			    !containsDoorAt(*room, level.cellToPoint(wrapAdd(corner, w))) &&
			    mapAt(map, wrapAdd(corner, 1)) != Terrain::TRAP &&
			    mapAt(map, wrapSub(corner, w)) != Terrain::TRAP) {
				mapAt(map, corner) = Terrain::WALL;
				level.traps.remove(corner);
			}
		}

		if (Random::Int(s) > 8) {
			const int corner = wrapAdd(wrapSub(room->right, 1),
			                           wrapMul(wrapSub(room->bottom, 1), w));
			if ((terrainFlags(mapAt(map, corner)) & Terrain::SOLID) == 0 &&
			    mapAt(map, wrapAdd(corner, 1)) == Terrain::WALL &&
			    !containsDoorAt(*room, level.cellToPoint(wrapAdd(corner, 1))) &&
			    mapAt(map, wrapAdd(corner, w)) == Terrain::WALL &&
			    !containsDoorAt(*room, level.cellToPoint(wrapAdd(corner, w))) &&
			    mapAt(map, wrapSub(corner, 1)) != Terrain::TRAP &&
			    mapAt(map, wrapSub(corner, w)) != Terrain::TRAP) {
				mapAt(map, corner) = Terrain::WALL;
				level.traps.remove(corner);
			}
		}
	}

	for (int i = w + 1; i < wrapSub(l, w); i++) {
		if (mapAt(map, i) == Terrain::EMPTY) {
			int n = 0;
			if (mapAt(map, i + 1) == Terrain::WALL) {
				n++;
			}
			if (mapAt(map, i - 1) == Terrain::WALL) {
				n++;
			}
			if (mapAt(map, i + w) == Terrain::WALL) {
				n++;
			}
			if (mapAt(map, i - w) == Terrain::WALL) {
				n++;
			}
			if (Random::Int(6) <= n) {
				mapAt(map, i) = Terrain::EMPTY_DECO;
			}
		}
	}

	generateGold(level, rooms);
}

// Java: protected void generateGold(Level level, ArrayList<Room> rooms)
// (:135-147)
void CavesPainter::generateGold(Level& level, spd::ArrayList<Room*>& rooms) {
	(void)rooms;
	const int w = level.width();
	const int l = level.length();
	std::vector<int32_t>& map = level.map;

	for (int i = 0; i < wrapSub(l, w); i++) {
		if (mapAt(map, i) == Terrain::WALL &&
		    DungeonTileSheet::floorTile(mapAt(map, i + w)) &&
		    Random::Int(4) == 0) {
			mapAt(map, i) = Terrain::WALL_DECO;
		}
	}
}

}  // namespace painters
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
