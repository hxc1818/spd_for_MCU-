// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.painters.RegularPainter
// (SPN v4.0.3). See RegularPainter.h for the RNG-order contract and the
// documented stubs.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/RegularPainter.h"

#include <climits>
#include <cstdint>
#include <cstring>

#include "compat/java_list.h"
#include "compat/java_string.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/TrapMechanism.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Patch.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/StandardRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/Trap.h"
#include "game/com/watabou/utils/BArray.h"
#include "game/com/watabou/utils/Graph.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"
#include "game/com/watabou/utils/Rect.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace painters {

using spd::game::com::watabou::utils::BoolArray;
using spd::game::com::watabou::utils::Graph;
using spd::game::com::watabou::utils::Node;
using spd::game::com::watabou::utils::PathFinder;
using spd::game::com::watabou::utils::Point;
using spd::game::com::watabou::utils::Random;
using spd::game::com::watabou::utils::Rect;

using rooms::standard::StandardRoom;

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

// Java class names for the -fno-rtti instanceof chain (Room.h).
constexpr const char* kSpecialRoom =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.SpecialRoom";
constexpr const char* kConnectionRoom =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.connection."
	"ConnectionRoom";

// Java's `(StandardRoom) r` (:213-214): a checked downcast. RTTI is banned, so
// the isInstanceOf chain decides, and a non-standard room is Java's
// ClassCastException.
StandardRoom& asStandardRoom(Room& r) {
	if (!r.isInstanceOf(StandardRoom::JAVA_CLASS_NAME)) {
		spd::throwJavaException(
			"ClassCastException",
			"RegularPainter: %s cannot be cast to StandardRoom",
			r.javaClassName());
	}
	return static_cast<StandardRoom&>(r);
}

// SEAM defaults: a normal (non-tutorial) run with the guide page found.
bool defaultIntro() {
	return false;
}
bool defaultGuideSearchingFound() {
	return true;
}

RegularPainter::BoolProvider introProvider = &defaultIntro;
RegularPainter::BoolProvider guideSearchingFoundProvider =
	&defaultGuideSearchingFound;

// Java array accesses on the level map: in bounds by construction after
// setSize(); an out-of-range cell is Java's ArrayIndexOutOfBoundsException,
// never undefined behaviour.
int32_t& mapAt(Level& l, int cell) {
	if (cell < 0 || static_cast<size_t>(cell) >= l.map.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "RegularPainter: map cell %d, map %d", cell,
		                        static_cast<int>(l.map.size()));
	}
	return l.map[static_cast<size_t>(cell)];
}

bool boolAt(const BoolArray& a, int i) {
	if (i < 0 || static_cast<size_t>(i) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "RegularPainter: boolean index %d, length %d",
		                        i, static_cast<int>(a.size()));
	}
	return a[static_cast<size_t>(i)] != 0;
}

// Java: Terrain.flags[l.map[i]] -- a checked read of the 256-entry table.
int32_t terrainFlagsAt(Level& l, int cell) {
	const int32_t terrain = mapAt(l, cell);
	if (terrain < 0 || terrain >= 256) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"RegularPainter: terrain id %d is outside Terrain.flags[256]",
			terrain);
	}
	return Terrain::flags[static_cast<size_t>(terrain)];
}

// Java: ArrayList<Integer>.remove( Integer ) -- removes the first equal
// *value*, not the element at that index (remove(int) would be the index).
void removeValue(spd::ArrayList<int>& list, int value) {
	const int index = list.indexOf(value);
	if (index >= 0) {
		list.remove(index);
	}
}

// Java: Reflection.newInstance( trapClasses[...] ) with the `(Trap)` cast.
// The registry constructs the object; the name check is the -fno-rtti
// ClassCastException the Level::createMob path already uses.
spd::Ref<traps::Trap> newTrapInstance(const spd::Class* cls) {
	if (cls == nullptr) {
		// Java: Reflection.newInstance(null) -> NullPointerException.
		spd::throwJavaException(
			"NullPointerException",
			"RegularPainter::paintTraps: trap class is null");
	}
	spd::Bundlable* const raw = cls->factory();
	if (raw == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"RegularPainter::paintTraps: registry factory for %s returned null",
			cls->name);
	}
	if (std::strcmp(raw->javaClassName(), cls->name) != 0) {
		spd::throwJavaException(
			"ClassCastException",
			"RegularPainter::paintTraps: registry entry %s constructed %s",
			cls->name, raw->javaClassName());
	}
	return spd::Ref<traps::Trap>(static_cast<traps::Trap*>(raw));
}

}  // namespace

// ---------------------------------------------------------------------------
// Configuration (:50-77)
// ---------------------------------------------------------------------------

RegularPainter& RegularPainter::setWater(float fill, int smoothness) {
	waterFill = fill;
	waterSmoothness = smoothness;
	return *this;
}

RegularPainter& RegularPainter::setGrass(float fill, int smoothness) {
	grassFill = fill;
	grassSmoothness = smoothness;
	return *this;
}

RegularPainter& RegularPainter::setTraps(
	int num, const std::vector<const spd::Class*>& classes,
	const std::vector<float>& chances) {
	nTraps = num;
	trapClasses = classes;
	trapChances = chances;
	return *this;
}

void RegularPainter::setIntroProvider(BoolProvider provider) {
	introProvider = provider ? provider : &defaultIntro;
}

void RegularPainter::setGuideSearchingFoundProvider(BoolProvider provider) {
	guideSearchingFoundProvider =
		provider ? provider : &defaultGuideSearchingFound;
}

// ---------------------------------------------------------------------------
// paint (:79-156)
// ---------------------------------------------------------------------------

// Java: protected int padding(Level level) (:79-81)
int RegularPainter::padding(Level& level) {
	return level.feeling == Level::Feeling::CHASM ? 2 : 1;
}

bool RegularPainter::paint(Level& level, spd::ArrayList<Room*>& rooms) {
	return paintImpl(level, &rooms);
}

bool RegularPainter::paint(Level& level) {
	return paintImpl(level, nullptr);
}

bool RegularPainter::paintImpl(Level& level,
                               spd::ArrayList<Room*>* roomsOrNull) {
	spd::ArrayList<Room*> noRooms;

	// painter can be used without rooms
	if (roomsOrNull != nullptr) {
		const int pad = padding(level);

		int32_t leftMost = INT32_MAX;
		int32_t topMost = INT32_MAX;

		for (Room* r : *roomsOrNull) {
			if (r->left < leftMost) leftMost = r->left;
			if (r->top < topMost) topMost = r->top;
		}

		leftMost = wrapSub(leftMost, pad);
		topMost = wrapSub(topMost, pad);

		int32_t rightMost = 0;
		int32_t bottomMost = 0;

		for (Room* r : *roomsOrNull) {
			// Java: r.shift(-leftMost, -topMost); negation wraps at INT_MIN.
			r->shift(wrapSub(0, leftMost), wrapSub(0, topMost));
			if (r->right > rightMost) rightMost = r->right;
			if (r->bottom > bottomMost) bottomMost = r->bottom;
		}

		rightMost = wrapAdd(rightMost, pad);
		bottomMost = wrapAdd(bottomMost, pad);

		// add 1 to account for 0 values
		level.setSize(wrapAdd(rightMost, 1), wrapAdd(bottomMost, 1));
	} else {
		// check if the level's size was already initialized by something else
		if (level.length() == 0) return false;

		// easier than checking for null everywhere
		roomsOrNull = &noRooms;
	}

	spd::ArrayList<Room*>& rooms = *roomsOrNull;

	// Java: Random.shuffle(rooms) -- java.util.Collections.shuffle(list,
	// generators.peek()) on the ArrayList.
	Random::shuffle(rooms.vec());

	// Java: for (Room r : rooms.toArray(new Room[0])) -- an iteration over a
	// snapshot; a room's paint() may not mutate the level's room list, but the
	// snapshot is what Java iterates.
	const std::vector<Room*> snapshot = rooms.toArray();
	for (Room* r : snapshot) {
		if (r->connected.isEmpty()) {
			// Java: Game.reportException(new RuntimeException(...)); non-fatal.
			spd::javaLog(
				"Painting a room with no connections! Room:%s Seed:%lld "
				"Depth:%d",
				r->javaClassName(),
				static_cast<long long>(Dungeon::seed),
				static_cast<int>(Dungeon::depth));
			if (r->isInstanceOf(kSpecialRoom)) return false;
		}
		placeDoors(*r);
		r->paint(level);
	}

	paintDoors(level, rooms);

	// use a separate RNG here so that extra painting variance doesn't affect
	// the rest of levelgen
	// e.g. this minimizes mossy clump's effect on levelgen
	Random::pushGenerator(Random::Long());

	if (waterFill > 0.0f) {
		paintWater(level, rooms);
	}

	if (grassFill > 0.0f) {
		paintGrass(level, rooms);
	}

	if (nTraps > 0) {
		paintTraps(level, rooms);
	}

	decorate(level, rooms);

	Random::popGenerator();

	return true;
}

// Java: private void placeDoors(Room r) (:160-184)
void RegularPainter::placeDoors(Room& r) {
	for (Room* n : r.connected.keySet()) {
		spd::Ref<Room::Door> door = r.connected.get(n);
		if (door == nullptr) {
			const Rect i = r.intersect(*n);
			spd::ArrayList<Point> doorSpots;
			for (const Point& p : i.getPoints()) {
				if (r.canConnect(p) && n->canConnect(p)) doorSpots.add(p);
			}
			if (doorSpots.isEmpty()) {
				// Java: ShatteredPixelDungeon.reportException(...); continues.
				spd::javaLog("Could not place a door! r=%s n=%s",
				             r.javaClassName(), n->javaClassName());
				continue;
			}
			door = spd::makeRef<Room::Door>(*Random::element(doorSpots.vec()));

			r.connected.put(n, door);
			n->connected.put(&r, door);
		}
	}
}

// Java: public float hiddenDoorChance(Level l) (:186-197)
float RegularPainter::hiddenDoorChance(Level& l) {
	float chance = 0.0f;
	if (Dungeon::depth > 1) {
		// chance for a hidden door scales from 2/20 on floor 2 to 20/20 on
		// floor 20
		chance = spd::Math::min(1.0f, static_cast<float>(Dungeon::depth) / 20.0f);
	}
	if (l.feeling == Level::Feeling::SECRETS) {
		// pull the value of extra secret doors toward 50% on secrets level feel
		chance = (0.5f + chance) / 2.0f;
	}
	return chance;
}

// Java: protected void paintDoors(Level l, ArrayList<Room> rooms) (:199-308)
void RegularPainter::paintDoors(Level& l, spd::ArrayList<Room*>& rooms) {
	const float hiddenDoorChance = this->hiddenDoorChance(l);

	spd::HashMap<Room*, Room*> roomMerges;

	for (Room* r : rooms) {
		for (Room* n : r->connected.keySet()) {
			// normal sized rooms can be merged at most once. Large and Giant
			// rooms can be merged many times
			if (roomMerges.get(r) == n || roomMerges.get(n) == r) {
				continue;
			} else if (!roomMerges.containsKey(r) &&
			           !roomMerges.containsKey(n) &&
			           mergeRooms(l, *r, *n, r->connected.get(n).get(),
			                       Terrain::EMPTY)) {
				StandardRoom& sr = asStandardRoom(*r);
				StandardRoom& sn = asStandardRoom(*n);
				if (sr.sizeCat == &StandardRoom::SizeCategory::NORMAL) {
					roomMerges.put(r, n);
				}
				if (sn.sizeCat == &StandardRoom::SizeCategory::NORMAL) {
					roomMerges.put(n, r);
				}
				continue;
			}

			const spd::Ref<Room::Door> d = r->connected.get(n);
			if (d == nullptr) {
				// Java dereferences the null Door here.
				spd::throwJavaException(
					"NullPointerException",
					"RegularPainter::paintDoors: no Door between %s and %s",
					r->javaClassName(), n->javaClassName());
			}
			const int door = wrapAdd(d->x, wrapMul(d->y, l.width()));

			if (d->type == Room::Door::Type::REGULAR) {
				if (Random::Float() < hiddenDoorChance) {
					d->type = Room::Door::Type::HIDDEN;
					// all standard rooms must have an unbroken path to all
					// other standard rooms
					if (l.feeling != Level::Feeling::SECRETS) {
						Graph::buildDistanceMap(rooms, r);
						if (n->distance() == INT32_MAX) {
							d->type = Room::Door::Type::UNLOCKED;
						}
						// on a secrets level, rooms just have to not be
						// totally isolated
					} else {
						int roomsInGraph = 0;
						Graph::buildDistanceMap(rooms, r);
						for (Room* rDest : rooms) {
							if (rDest->distance() != INT32_MAX &&
							    !rDest->isInstanceOf(kConnectionRoom)) {
								roomsInGraph++;
							}
						}
						if (roomsInGraph < 2) {
							d->type = Room::Door::Type::UNLOCKED;
						} else {
							roomsInGraph = 0;
							Graph::buildDistanceMap(rooms, n);
							for (Room* nDest : rooms) {
								if (nDest->distance() != INT32_MAX &&
								    !nDest->isInstanceOf(kConnectionRoom)) {
									roomsInGraph++;
								}
							}
							if (roomsInGraph < 2) {
								d->type = Room::Door::Type::UNLOCKED;
							}
						}
					}
					Graph::buildDistanceMap(rooms, r);
					// don't hide if it would make this room only accessible
					// by hidden doors, unless we're on a secrets depth
					if (l.feeling != Level::Feeling::SECRETS &&
					    n->distance() == INT32_MAX) {
						d->type = Room::Door::Type::UNLOCKED;
					}
				} else {
					d->type = Room::Door::Type::UNLOCKED;
				}
			}

			// unlocked entrance doors on floor 1 are hidden during tutorial
			// unlocked entrance doors on floor 2 are hidden if the player
			// hasn't picked up 2nd guidebook page
			if (d->type == Room::Door::Type::UNLOCKED &&
			    (r->isEntrance() || n->isEntrance())) {
				if ((Dungeon::depth == 1 && introProvider()) ||
				    (Dungeon::depth == 2 && !guideSearchingFoundProvider())) {
					d->type = Room::Door::Type::HIDDEN;
				}
			}

			switch (d->type) {
			case Room::Door::Type::EMPTY:
				Painter::set(l, door, Terrain::EMPTY);
				break;
			case Room::Door::Type::TUNNEL:
				Painter::set(l, door, l.tunnelTile());
				break;
			case Room::Door::Type::WATER:
				Painter::set(l, door, Terrain::WATER);
				break;
			case Room::Door::Type::UNLOCKED:
				Painter::set(l, door, Terrain::DOOR);
				break;
			case Room::Door::Type::HIDDEN:
				Painter::set(l, door, Terrain::SECRET_DOOR);
				break;
			case Room::Door::Type::BARRICADE:
				Painter::set(l, door, Terrain::BARRICADE);
				break;
			case Room::Door::Type::LOCKED:
				Painter::set(l, door, Terrain::LOCKED_DOOR);
				break;
			case Room::Door::Type::CRYSTAL:
				Painter::set(l, door, Terrain::CRYSTAL_DOOR);
				break;
			case Room::Door::Type::WALL:
				Painter::set(l, door, Terrain::WALL);
				break;
			case Room::Door::Type::REGULAR:
				// Java's switch has no REGULAR case: the map cell is left as
				// it was.
				break;
			}
		}
	}
}

// Java: protected boolean mergeRooms(Level l, Room r, Room n, Point start,
//                                     int mergeTerrain) (:310-364)
bool RegularPainter::mergeRooms(Level& l, Room& r, Room& n,
                                const Point* start, int mergeTerrain) {
	const Rect intersect = r.intersect(n);
	if (intersect.left == intersect.right) {
		Rect merge;
		merge.left = merge.right = intersect.left;
		merge.top = merge.bottom =
			start != nullptr ? start->y : intersect.center().y;

		Point p(merge.left, merge.top);
		while (merge.top > intersect.top &&
		       n.canMerge(l, r, p, mergeTerrain) &&
		       r.canMerge(l, n, p, mergeTerrain)) {
			merge.top = wrapSub(merge.top, 1);
			p.y = wrapSub(p.y, 1);
		}
		p.y = merge.bottom;
		while (merge.bottom < intersect.bottom &&
		       n.canMerge(l, r, p, mergeTerrain) &&
		       r.canMerge(l, n, p, mergeTerrain)) {
			merge.bottom = wrapAdd(merge.bottom, 1);
			p.y = wrapAdd(p.y, 1);
		}

		if (merge.height() >= 3) {
			r.merge(l, n,
			        Rect(merge.left, wrapAdd(merge.top, 1),
			             wrapAdd(merge.left, 1), merge.bottom),
			        mergeTerrain);
			return true;
		}
		return false;

	} else if (intersect.top == intersect.bottom) {
		Rect merge;
		merge.left = merge.right =
			start != nullptr ? start->x : intersect.center().x;
		merge.top = merge.bottom = intersect.top;

		Point p(merge.left, merge.top);
		while (merge.left > intersect.left &&
		       n.canMerge(l, r, p, mergeTerrain) &&
		       r.canMerge(l, n, p, mergeTerrain)) {
			merge.left = wrapSub(merge.left, 1);
			p.x = wrapSub(p.x, 1);
		}
		p.x = merge.right;
		while (merge.right < intersect.right &&
		       n.canMerge(l, r, p, mergeTerrain) &&
		       r.canMerge(l, n, p, mergeTerrain)) {
			merge.right = wrapAdd(merge.right, 1);
			p.x = wrapAdd(p.x, 1);
		}

		if (merge.width() >= 3) {
			r.merge(l, n,
			        Rect(wrapAdd(merge.left, 1), merge.top, merge.right,
			             wrapAdd(merge.top, 1)),
			        mergeTerrain);
			return true;
		}
		return false;

	} else {
		return false;
	}
}

// ---------------------------------------------------------------------------
// Water / grass / traps (:366-506)
// ---------------------------------------------------------------------------

// Java: protected void paintWater(Level l, ArrayList<Room> rooms) (:366-386)
void RegularPainter::paintWater(Level& l, spd::ArrayList<Room*>& rooms) {
	const BoolArray lake = Patch::generate(l.width(), l.height(), waterFill,
	                                       waterSmoothness, true);

	if (!rooms.isEmpty()) {
		for (Room* r : rooms) {
			for (const Point& p : r->waterPlaceablePoints()) {
				const int i = l.pointToCell(p);
				if (boolAt(lake, i) && mapAt(l, i) == Terrain::EMPTY) {
					mapAt(l, i) = Terrain::WATER;
				}
			}
		}
	} else {
		for (int i = 0; i < l.length(); i++) {
			if (boolAt(lake, i) && mapAt(l, i) == Terrain::EMPTY) {
				mapAt(l, i) = Terrain::WATER;
			}
		}
	}
}

// Java: protected void paintGrass(Level l, ArrayList<Room> rooms) (:388-427)
void RegularPainter::paintGrass(Level& l, spd::ArrayList<Room*>& rooms) {
	const BoolArray grass = Patch::generate(l.width(), l.height(), grassFill,
	                                        grassSmoothness, true);

	std::vector<int> grassCells;

	if (!rooms.isEmpty()) {
		for (Room* r : rooms) {
			for (const Point& p : r->grassPlaceablePoints()) {
				const int i = l.pointToCell(p);
				if (boolAt(grass, i) && mapAt(l, i) == Terrain::EMPTY) {
					grassCells.push_back(i);
				}
			}
		}
	} else {
		for (int i = 0; i < l.length(); i++) {
			if (boolAt(grass, i) && mapAt(l, i) == Terrain::EMPTY) {
				grassCells.push_back(i);
			}
		}
	}

	// Adds chaos to grass height distribution. Ratio of high grass depends on
	// fill and smoothing
	for (const int i : grassCells) {
		if (l.heaps.get(i) != nullptr || l.findMob(i) != nullptr) {
			mapAt(l, i) = Terrain::GRASS;
			continue;
		}

		int count = 1;
		for (const int n : PathFinder::NEIGHBOURS8) {
			if (boolAt(grass, wrapAdd(i, n))) {
				count++;
			}
		}
		mapAt(l, i) = (Random::Float() < static_cast<float>(count) / 12.0f)
		                  ? Terrain::HIGH_GRASS
		                  : Terrain::GRASS;
	}
}

// Java: protected void paintTraps(Level l, ArrayList<Room> rooms) (:429-506)
void RegularPainter::paintTraps(Level& l, spd::ArrayList<Room*>& rooms) {
	spd::ArrayList<int> validCells;

	if (!rooms.isEmpty()) {
		for (Room* r : rooms) {
			for (const Point& p : r->trapPlaceablePoints()) {
				const int i = l.pointToCell(p);
				if (mapAt(l, i) == Terrain::EMPTY) {
					validCells.add(i);
				}
			}
		}
	} else {
		for (int i = 0; i < l.length(); i++) {
			if (mapAt(l, i) == Terrain::EMPTY) {
				validCells.add(i);
			}
		}
	}

	// no more than one trap every 5 valid tiles.
	nTraps = spd::Math::min(nTraps, validCells.size() / 5);

	// for traps that want to avoid being in enclosed spaces
	spd::ArrayList<int> validOpenSpace;

	// temporarily use the passable array for the next step
	for (int i = 0; i < l.length(); i++) {
		l.passable[static_cast<size_t>(i)] =
		    (terrainFlagsAt(l, i) & Terrain::PASSABLE) != 0 ? 1 : 0;
	}

	// basically an open space calculation
	for (const int i : validCells) {
		if ((boolAt(l.passable, i + PathFinder::CIRCLE4[0]) ||
		     boolAt(l.passable, i + PathFinder::CIRCLE4[2])) &&
		    (boolAt(l.passable, i + PathFinder::CIRCLE4[1]) ||
		     boolAt(l.passable, i + PathFinder::CIRCLE4[3]))) {
			validOpenSpace.add(i);
		}
	}

	// no more than one trap every 5 valid tiles. (Java repeats the line)
	nTraps = spd::Math::min(nTraps, validCells.size() / 5);

	if (trapClasses.empty() || trapChances.empty()) {
		// SEAM: this level's trap table is still unported (CityLevel,
		// PrisonLevel, CavesLevel and HallsLevel return empty vectors because
		// their Trap subclasses were not wired in). Java always has a table
		// here, so there is nothing to select from.
		spd::throwJavaException(
			"UnsupportedOperationException",
			"RegularPainter::paintTraps: trapClasses()/trapChances() are "
			"empty (City/Prison/Caves/HallsLevel still return {}); %d "
			"trap(s) were requested",
			nTraps);
	}

	const float revealedChance =
	    items::trinkets::TrapMechanism::revealHiddenTrapChance();
	float revealInc = 0;

	// 5x traps on traps level feeling, but the extra traps are all visible
	for (int i = 0; i < (l.feeling == Level::Feeling::TRAPS
	                        ? wrapMul(5, nTraps)
	                        : nTraps);
	     i++) {
		const int classIndex = Random::chances(trapChances);
		if (classIndex < 0 ||
		    static_cast<size_t>(classIndex) >= trapClasses.size()) {
			// Java: trapClasses[Random.chances(trapChances)] -- a bad index is
			// an ArrayIndexOutOfBoundsException there.
			spd::throwJavaException(
				"ArrayIndexOutOfBoundsException",
				"RegularPainter::paintTraps: trap chances index %d, %d "
				"class(es)",
				classIndex, static_cast<int>(trapClasses.size()));
		}
		const spd::Ref<traps::Trap> trap =
		    newTrapInstance(trapClasses[static_cast<size_t>(classIndex)]);

		int trapPos;
		if (trap->avoidsClosedSpaces && !validOpenSpace.isEmpty()) {
			const int* const chosen = Random::element(validOpenSpace.vec());
			if (chosen == nullptr) {
				spd::throwJavaException(
					"IndexOutOfBoundsException",
					"RegularPainter::paintTraps: no open-space cell to pick");
			}
			trapPos = *chosen;
		} else {
			const int* const chosen = Random::element(validCells.vec());
			if (chosen == nullptr) {
				spd::throwJavaException(
					"IndexOutOfBoundsException",
					"RegularPainter::paintTraps: no valid cell to pick");
			}
			trapPos = *chosen;
		}
		// removes the integer object, not at the index
		removeValue(validCells, trapPos);
		removeValue(validOpenSpace, trapPos);

		// open space traps cannot be adjacent
		for (const int offset : PathFinder::CIRCLE4) {
			removeValue(validOpenSpace, wrapAdd(trapPos, offset));
		}

		revealInc += revealedChance;
		if (i >= nTraps || revealInc >= 1.0f) {
			trap->reveal();
			revealInc -= 1.0f;
		} else {
			trap->hide();
		}

		l.setTrap(trap, trapPos);
		// some traps will not be hidden
		mapAt(l, trapPos) =
		    trap->visible ? Terrain::TRAP : Terrain::SECRET_TRAP;
	}
}

}  // namespace painters
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
