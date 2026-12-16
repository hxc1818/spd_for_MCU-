// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.
// RegionDecoPatchEntranceRoom (SPN v4.0.3). See RegionDecoPatchEntranceRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/entrance/RegionDecoPatchEntranceRoom.h"

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/LevelTransition.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/entrance/EntranceRoom.h"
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
namespace standard {
namespace entrance {

using spd::game::com::watabou::utils::PathFinder;
using spd::game::com::watabou::utils::Point;
using spd::game::com::watabou::utils::Random;

using painters::Painter;

// Java: @Override public int minHeight() { return Math.max(7, super.minHeight()); }
int RegionDecoPatchEntranceRoom::minHeight() const {
	return spd::Math::max(7, RegionDecoPatchRoom::minHeight());
}

// Java: @Override public int minWidth() { return Math.max(7, super.minWidth()); }
int RegionDecoPatchEntranceRoom::minWidth() const {
	return spd::Math::max(7, RegionDecoPatchRoom::minWidth());
}

// Java: @Override public boolean isEntrance() { return true; }
bool RegionDecoPatchEntranceRoom::isEntrance() const {
	return true;
}

// Java: @Override public boolean canMerge(Level l, Room other, Point p,
//                                          int mergeTerrain)
//   if (Dungeon.depth <= 2) return false; else return super.canMerge(...);
bool RegionDecoPatchEntranceRoom::canMerge(Level& l, Room& other, const Point& p,
                                           int mergeTerrain) {
	if (Dungeon::depth <= 2) {
		return false;
	}
	return RegionDecoPatchRoom::canMerge(l, other, p, mergeTerrain);
}

// Java: @Override public boolean canPlaceTrap(Point p)
//   if (Dungeon.depth == 1) return false; else return super.canPlaceTrap(p);
bool RegionDecoPatchEntranceRoom::canPlaceTrap(const Point& p) const {
	if (Dungeon::depth == 1) {
		return false;
	}
	return RegionDecoPatchRoom::canPlaceTrap(p);
}

// Java: @Override public void paint(Level level)
void RegionDecoPatchEntranceRoom::paint(Level& level) {
	RegionDecoPatchRoom::paint(level);

	int entrance;
	int tries = 30;
	bool valid;
	do {
		entrance = level.pointToCell(random(2));

		// need extra logic here as these rooms can spawn small and cramped in
		// very rare cases
		if (tries-- > 0) {
			valid = level.map[static_cast<size_t>(entrance)] !=
			            Terrain::REGION_DECO &&
			        level.findMob(entrance) == nullptr;
		} else {
			valid = false;
			for (int i : PathFinder::NEIGHBOURS4) {
				if (level.map[static_cast<size_t>(entrance + i)] !=
				    Terrain::REGION_DECO) {
					valid = true;
				}
			}
			valid = valid && level.findMob(entrance) == nullptr;
		}
	} while (!valid);
	Painter::set(level, entrance, Terrain::ENTRANCE);

	for (int i : PathFinder::NEIGHBOURS8) {
		Painter::set(level, entrance + i, Terrain::EMPTY);
	}

	if (Dungeon::depth == 1) {
		level.transitions.add(spd::makeRef<features::LevelTransition>(
			level, entrance, features::LevelTransition::Type::SURFACE));
	} else {
		level.transitions.add(spd::makeRef<features::LevelTransition>(
			level, entrance,
			features::LevelTransition::Type::REGULAR_ENTRANCE));
	}

	EntranceRoom::placeEarlyGuidePages(level, *this);
}

const char* RegionDecoPatchEntranceRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py). The name is a
// LITERAL on purpose: the generator only recognises string-literal
// registrations.
namespace {

const bool kRegisteredRegionDecoPatchEntranceRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.RegionDecoPatchEntranceRoom",
	RegionDecoPatchEntranceRoom);

}  // namespace

}  // namespace entrance
}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
