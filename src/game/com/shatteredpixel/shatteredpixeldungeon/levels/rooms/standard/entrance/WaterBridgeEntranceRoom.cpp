// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.
// WaterBridgeEntranceRoom (SPN v4.0.3). See WaterBridgeEntranceRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/entrance/WaterBridgeEntranceRoom.h"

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

// Java: @Override public int minWidth() { return Math.max(7, super.minWidth()); }
int WaterBridgeEntranceRoom::minWidth() const {
	return spd::Math::max(7, WaterBridgeRoom::minWidth());
}

// Java: @Override public int minHeight() { return Math.max(7, super.minHeight()); }
int WaterBridgeEntranceRoom::minHeight() const {
	return spd::Math::max(7, WaterBridgeRoom::minHeight());
}

// Java: @Override public boolean isEntrance() { return true; }
bool WaterBridgeEntranceRoom::isEntrance() const {
	return true;
}

// Java: @Override public boolean canMerge(Level l, Room other, Point p,
//                                          int mergeTerrain)
//   if (Dungeon.depth <= 2) return false; else return super.canMerge(...);
bool WaterBridgeEntranceRoom::canMerge(Level& l, Room& other, const Point& p,
                                       int mergeTerrain) {
	if (Dungeon::depth <= 2) {
		return false;
	}
	return WaterBridgeRoom::canMerge(l, other, p, mergeTerrain);
}

// Java: @Override public boolean canPlaceTrap(Point p)
//   if (Dungeon.depth == 1) return false; else return super.canPlaceTrap(p);
bool WaterBridgeEntranceRoom::canPlaceTrap(const Point& p) const {
	if (Dungeon::depth == 1) {
		return false;
	}
	return WaterBridgeRoom::canPlaceTrap(p);
}

// Java: @Override public void paint(Level level)
void WaterBridgeEntranceRoom::paint(Level& level) {
	WaterBridgeRoom::paint(level);

	int entrance;
	do {
		entrance = level.pointToCell(random(2));
		// Java dereferences spaceRect in the loop condition; paint() above has
		// just set it. Checking here keeps Java's draw-before-NPE order.
		if (!spaceRect.has_value()) {
			spd::throwJavaException(
				"NullPointerException",
				"WaterBridgeEntranceRoom::paint(): spaceRect is null");
		}
	} while (spaceRect->inside(level.cellToPoint(entrance)) ||
	         level.findMob(entrance) != nullptr);

	for (int i : PathFinder::NEIGHBOURS8) {
		Painter::set(level, entrance + i, Terrain::EMPTY);
	}

	Painter::set(level, entrance, Terrain::ENTRANCE);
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

const char* WaterBridgeEntranceRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py). The name is a
// LITERAL on purpose: the generator only recognises string-literal
// registrations.
namespace {

const bool kRegisteredWaterBridgeEntranceRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.WaterBridgeEntranceRoom",
	WaterBridgeEntranceRoom);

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
