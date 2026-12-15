// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.RotGardenRoom
// (SPN v4.0.3), implementation. RotGardenRoom.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/RotGardenRoom.h"

#include <algorithm>
#include <cstdint>
#include <vector>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/RotHeart.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/RotLasher.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/keys/IronKey.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"
#include "game/com/watabou/utils/BArray.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace quest {

using spd::game::com::watabou::utils::BoolArray;
using spd::game::com::watabou::utils::PathFinder;
using spd::game::com::watabou::utils::Point;
using spd::game::com::watabou::utils::Random;
using painters::Painter;

namespace {

const char* const kRotGardenRoomName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.RotGardenRoom";

// Java indexes level.map[cell] unchecked.
int32_t& mapAt(Level& level, int cell, const char* where) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.map.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: map[%d], length %d", where, cell,
		                        static_cast<int>(level.map.size()));
	}
	return level.map[static_cast<size_t>(cell)];
}

// Java indexes PathFinder.distance[cell] unchecked.
int32_t distanceAt(int cell, const char* where) {
	if (cell < 0 ||
	    static_cast<size_t>(cell) >= PathFinder::distance.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"%s: PathFinder.distance[%d], length %d", where, cell,
			static_cast<int>(PathFinder::distance.size()));
	}
	return PathFinder::distance[static_cast<size_t>(cell)];
}

// Java indexes boolean[] passable[cell] unchecked.
uint8_t& passableAt(BoolArray& passable, int cell, const char* where) {
	if (cell < 0 || static_cast<size_t>(cell) >= passable.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: passable[%d], length %d", where, cell,
		                        static_cast<int>(passable.size()));
	}
	return passable[static_cast<size_t>(cell)];
}

// Java: candidates.remove(i) with an Integer calls remove(Object). The ported
// ArrayList's object overload is disabled for integral T (java_list.h), so
// remove(i) would remove an INDEX; this does Java's remove(Object).
void removeInteger(spd::ArrayList<int32_t>& list, int32_t value) {
	const int index = list.indexOf(value);
	if (index >= 0) {
		list.remove(index);
	}
}

}  // namespace

// Java: @Override public int minWidth() (:42-45) / minHeight() (:47-50)
int RotGardenRoom::minWidth() const {
	return 10;
}

int RotGardenRoom::minHeight() const {
	return 10;
}

// Java: public void paint(Level level) (:48-137)
void RotGardenRoom::paint(Level& level) {
	const spd::Ref<Door> entranceDoor = entrance();
	if (!entranceDoor) {
		spd::throwJavaException(
			"NullPointerException",
			"RotGardenRoom::paint: entrance() is null");
	}
	entranceDoor->set(Door::Type::LOCKED);
	level.addItemToSpawn(
		spd::makeRef<items::keys::IronKey>(Dungeon::depth));

	// define basic terrain, mostly high grass with some chaotically placed
	// wall tiles
	Painter::fill(level, *this, Terrain::WALL);
	Painter::set(level, *entranceDoor, Terrain::LOCKED_DOOR);

	spd::ArrayList<int32_t> candidates;
	BoolArray passable(static_cast<size_t>(level.length()), 0);
	const int entryPos = level.pointToCell(*entrance());
	int openCells;
	do {
		Painter::fill(level, *this, 1, Terrain::HIGH_GRASS);
		for (int i = 0; i < 12; i++) {
			Painter::set(level, random(1), Terrain::WALL);
		}
		for (int i = 0; i < 8; i++) {
			Painter::set(level, random(2), Terrain::WALL);
		}
		for (int i = 0; i < 4; i++) {
			Painter::set(level, random(3), Terrain::WALL);
		}
		Painter::drawInside(level, *this, *entranceDoor, 3,
		                    Terrain::HIGH_GRASS);

		for (size_t i = 0; i < passable.size(); i++) {
			passable[i] = level.map[i] != Terrain::WALL ? 1 : 0;
		}

		// place the heart in a slightly random location sufficiently far from
		// the entrance
		PathFinder::buildDistanceMap(entryPos, passable);
		candidates.clear();
		openCells = 0;
		for (const Point& p : getPoints()) {
			const int i = level.pointToCell(p);
			if (distanceAt(i, "RotGardenRoom::paint") != INT32_MAX) {
				openCells++;
				if (distanceAt(i, "RotGardenRoom::paint") >= 7) {
					candidates.add(i);
				}
			} else {
				// fill in grass tiles that are enclosed
				if (mapAt(level, i, "RotGardenRoom::paint") ==
				    Terrain::HIGH_GRASS) {
					mapAt(level, i, "RotGardenRoom::paint") = Terrain::WALL;
				}
			}
		}
		Random::shuffle(candidates.vec());
		int closestPos = 7;
		while (candidates.size() > 5) {
			const std::vector<int32_t> snapshot = candidates.toArray();
			for (const int32_t i : snapshot) {
				if (candidates.size() > 5 &&
				    distanceAt(i, "RotGardenRoom::paint") == closestPos) {
					removeInteger(candidates, i);
				}
			}
			closestPos++;
		}

		// retry if there are no distance candidates, or more than ~half the
		// room is closed off
	} while (candidates.isEmpty() || openCells < 35);
	const int32_t heartPos = *Random::element(candidates.vec());
	placePlant(level, heartPos, spd::makeRef<actors::mobs::RotHeart>());

	// place up to 6 lashers in such a way that there is always a safe path to
	// the heart
	BoolArray newPassable(passable);
	const int maxLashers = 6;
	for (int i = 1; i <= maxLashers; i++) {
		int pos;
		int tries = 50;
		do {
			pos = level.pointToCell(random());
			tries--;
		} while (tries > 0 &&
		         !validPlantPos(passable, newPassable, level, pos, heartPos,
		                        entryPos));
		if (tries <= 0) {
			break;
		}
		placePlant(level, pos, spd::makeRef<actors::mobs::RotLasher>());
	}

	// look for open diagonals near the heart and create open cardinals near
	// them. This is important so that the heart can spread gas
	for (size_t i = 0; i < PathFinder::CIRCLE8.size(); i += 2) {
		if (mapAt(level, heartPos + PathFinder::CIRCLE8[i],
		          "RotGardenRoom::paint") != Terrain::WALL) {
			Painter::set(level, heartPos + PathFinder::CIRCLE8[i + 1],
			             Terrain::HIGH_GRASS);
		}
	}
}

// Java: private static boolean validPlantPos(boolean[] passable,
//     boolean[] newPassable, Level level, int pos, int heartPos, int entryPos)
// (:139-174)
bool RotGardenRoom::validPlantPos(BoolArray& passable, BoolArray& newPassable,
                                  Level& level, int pos, int heartPos,
                                  int entryPos) {
	if (mapAt(level, pos, "RotGardenRoom::validPlantPos") !=
	    Terrain::HIGH_GRASS) {
		return false;
	}

	for (const int32_t i : PathFinder::NEIGHBOURS9) {
		if (level.findMob(pos + i) != nullptr) {
			return false;
		}
	}

	passableAt(newPassable, pos, "RotGardenRoom::validPlantPos") = 0;

	// if lasher isn't near heart, we can just use cardinal directions
	if (level.distance(pos, heartPos) > 2) {
		for (const int32_t i : PathFinder::NEIGHBOURS4) {
			passableAt(newPassable, pos + i,
			           "RotGardenRoom::validPlantPos") = 0;
		}
		// if it is near, has to count as blocking all adjacent
		// so that we can guarantee a safe tile to stay still in next to the
		// heart
	} else {
		for (const int32_t i : PathFinder::NEIGHBOURS8) {
			passableAt(newPassable, pos + i,
			           "RotGardenRoom::validPlantPos") = 0;
		}
	}

	PathFinder::buildDistanceMap(heartPos, newPassable);

	if (distanceAt(entryPos, "RotGardenRoom::validPlantPos") == INT32_MAX) {
		std::copy(passable.begin(), passable.end(), newPassable.begin());
		return false;
	} else {
		std::copy(newPassable.begin(), newPassable.end(), passable.begin());
		return true;
	}
}

// Java: private static void placePlant(Level level, int pos, Mob plant)
// (:176-181)
void RotGardenRoom::placePlant(Level& level, int pos,
                               const spd::Ref<actors::mobs::Mob>& plant) {
	plant->pos = pos;
	level.mobs.add(plant);

	Painter::set(level, pos, Terrain::GRASS);
}

const char* RotGardenRoom::javaClassName() const {
	return kRotGardenRoomName;
}

}  // namespace quest
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd

namespace {

const bool kRegisteredRotGardenRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest."
	"RotGardenRoom",
	spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::rooms::quest::
		RotGardenRoom);

}  // namespace
