// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.painters.MiningLevelPainter
// (SPN v4.0.3). See MiningLevelPainter.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/MiningLevelPainter.h"

#include <climits>
#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/quest/DarkGold.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"
#include "game/com/watabou/utils/Graph.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace painters {

using spd::game::com::watabou::utils::Graph;
using spd::game::com::watabou::utils::PathFinder;
using spd::game::com::watabou::utils::Point;
using spd::game::com::watabou::utils::Random;

namespace {

// Java int arithmetic wraps; C++ signed overflow is UB.
int32_t wrapAdd(int32_t a, int32_t b) {
	return static_cast<int32_t>(static_cast<uint32_t>(a) +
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
		                        "MiningLevelPainter: map cell %d, map %d",
		                        cell, static_cast<int>(map.size()));
	}
	return map[static_cast<size_t>(cell)];
}

constexpr const char* kMineSecretRoom =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest."
	"MineSecretRoom";

constexpr const char* kDarkGold =
	"com.shatteredpixel.shatteredpixeldungeon.items.quest.DarkGold";

// Keep DarkGold's TU (and its SPD_REGISTER_CLASS initializer) linked:
// generateGold names it only by its Java name through isInstanceOf(), and the
// generated registry drops the stub of every hand-registered class (the
// kLink pattern SewerLevel/Dungeon use). Never called.
spd::Ref<items::quest::DarkGold> (*volatile const kLinkDarkGold)() = []() {
	return spd::makeRef<items::quest::DarkGold>();
};

}  // namespace

// Java: @Override protected int padding(Level level) (:41-44)
int MiningLevelPainter::padding(Level& level) {
	(void)level;
	return 3;
}

// Java: public RegularPainter setGold(int amount) (:48-51)
RegularPainter& MiningLevelPainter::setGold(int amount) {
	goldToAdd = amount;
	return *this;
}

// Java: @Override protected void generateGold(Level level,
//                                              ArrayList<Room> rooms)
// (:53-118)
void MiningLevelPainter::generateGold(Level& level,
                                      spd::ArrayList<Room*>& rooms) {
	// we start by counting all the gold purposefully made by rooms
	for (int i = 0; i < level.length(); i++) {
		if (mapAt(level.map, i) == Terrain::WALL_DECO) {
			goldToAdd--;
		}
	}
	(void)kLinkDarkGold;
	for (const spd::Ref<items::Heap>& h : level.heaps.valueList()) {
		if (h == nullptr) {
			// Java: h.items on a null heap -> NullPointerException.
			spd::throwJavaException(
				"NullPointerException",
				"MiningLevelPainter::generateGold: heaps holds a null heap");
		}
		for (const spd::Ref<items::Item>& i : h->items) {
			// Java: if (i instanceof DarkGold) goldToAdd -= i.quantity();
			if (i != nullptr && i->isInstanceOf(kDarkGold)) {
				goldToAdd -= i->quantity();
			}
		}
	}

	std::vector<int32_t>& map = level.map;
	do {
		Random::shuffle(rooms.vec());
		for (Room* r : rooms) {
			if (r->isInstanceOf(kMineSecretRoom)) continue;

			spd::ArrayList<int> goldPosCandidates;
			for (const Point& p : r->getPoints()) {
				const int i = level.pointToCell(p);

				if (level.insideMap(i) && goldToAdd > 0 &&
				    mapAt(map, i) == Terrain::WALL) {
					for (const int j : PathFinder::NEIGHBOURS4) {
						if (level.insideMap(i + j) &&
						    mapAt(map, i + j) != Terrain::WALL) {
							const Point o = level.cellToPoint(i + j);
							if (r->inside(o)) {
								goldPosCandidates.add(i);
								break;
							}
						}
					}
				}
			}

			if (goldToAdd > 0 && !goldPosCandidates.isEmpty()) {
				const int pos = *Random::element(goldPosCandidates.vec());

				mapAt(map, pos) = Terrain::WALL_DECO;
				goldToAdd--;

				if (goldToAdd > 0) {
					int i = PathFinder::NEIGHBOURS4[static_cast<size_t>(
						Random::Int(4))];
					if (level.insideMap(pos + i) &&
					    mapAt(map, pos + i) == Terrain::WALL) {
						mapAt(map, pos + i) = Terrain::WALL_DECO;
						goldToAdd--;
					}
					if (Random::Int(2) == 0) {
						i = PathFinder::NEIGHBOURS4[static_cast<size_t>(
							Random::Int(4))];
						if (level.insideMap(pos + i) &&
						    mapAt(map, pos + i) == Terrain::WALL) {
							mapAt(map, pos + i) = Terrain::WALL_DECO;
							goldToAdd--;
						}
					}
				}
			}
		}
	} while (goldToAdd > 0);
}

// Java: @Override protected void paintDoors(Level l, ArrayList<Room> rooms)
// (:120-167)
void MiningLevelPainter::paintDoors(Level& l, spd::ArrayList<Room*>& rooms) {
	spd::HashMap<Room*, Room*> roomMerges;

	const float hiddenDoorChance = 0.90f;

	// wall doors will still be wall
	// hidden doors become wall tiles a bit later in painting
	// everything else usually becomes empty, but can be wall sometimes
	for (Room* r : rooms) {
		for (Room* n : r->connected.keySet()) {
			const spd::Ref<Room::Door> d = r->connected.get(n);
			if (d == nullptr) {
				// Java dereferences the null Door here.
				spd::throwJavaException(
					"NullPointerException",
					"MiningLevelPainter::paintDoors: no Door between %s and "
					"%s",
					r->javaClassName(), n->javaClassName());
			}
			const int door = wrapAdd(d->x, wrapMul(d->y, l.width()));

			if (d->type == Room::Door::Type::WALL ||
			    d->type == Room::Door::Type::HIDDEN) {
				mapAt(l.map, door) = Terrain::WALL;
			} else {
				// some of these are randomly hidden, using the same rules as
				// regular levels
				if (Random::Float() < hiddenDoorChance) {
					d->type = Room::Door::Type::HIDDEN;
					Graph::buildDistanceMap(rooms, r);
					if (n->distance() == INT32_MAX) {
						mapAt(l.map, door) = Terrain::EMPTY;
						d->type = Room::Door::Type::EMPTY;
					} else {
						mapAt(l.map, door) = Terrain::WALL;
					}
				} else {
					mapAt(l.map, door) = Terrain::EMPTY;
					d->type = Room::Door::Type::EMPTY;
				}
			}

			// if the door is empty, always merge the rooms
			if (mapAt(l.map, door) == Terrain::EMPTY) {
				if (roomMerges.get(r) == n || roomMerges.get(n) == r) {
					continue;
				} else if (mergeRooms(l, *r, *n, r->connected.get(n).get(),
				                      Terrain::EMPTY)) {
					roomMerges.put(r, n);
					roomMerges.put(n, r);
				}
			}
		}
	}
}

// Java: @Override protected void decorate(Level level, ArrayList<Room> rooms)
// (:169-179)
void MiningLevelPainter::decorate(Level& level,
                                  spd::ArrayList<Room*>& rooms) {
	CavesPainter::decorate(level, rooms);

	// no chasms allowed, replace with ground!
	for (int i = 0; i < level.length(); i++) {
		if (mapAt(level.map, i) == Terrain::CHASM) {
			mapAt(level.map, i) = Terrain::EMPTY;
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
