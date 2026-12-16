// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.
// RegionDecoBridgeExitRoom (SPN v4.0.3). See RegionDecoBridgeExitRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/exit/RegionDecoBridgeExitRoom.h"

#include <cstdint>

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/LevelTransition.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/watabou/utils/PathFinder.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {
namespace exit {

using spd::game::com::watabou::utils::PathFinder;

using painters::Painter;

namespace {

// Java map[...] throws on a bad index; C++ vector[] would be UB.
int32_t& mapAt(Level& level, int cell) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.map.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"RegionDecoBridgeExitRoom: map index %d, map %d", cell,
			static_cast<int>(level.map.size()));
	}
	return level.map[static_cast<size_t>(cell)];
}

}  // namespace

// Java: @Override public int minWidth() { return Math.max(8, super.minWidth()); }
// (:34-37)
int RegionDecoBridgeExitRoom::minWidth() const {
	return spd::Math::max(8, RegionDecoBridgeRoom::minWidth());
}

// Java: @Override public int minHeight() (:39-42)
int RegionDecoBridgeExitRoom::minHeight() const {
	return spd::Math::max(8, RegionDecoBridgeRoom::minHeight());
}

// Java: @Override public boolean isExit() { return true; } (:44-47)
bool RegionDecoBridgeExitRoom::isExit() const {
	return true;
}

// Java: @Override public void paint(Level level) (:49-73)
void RegionDecoBridgeExitRoom::paint(Level& level) {
	RegionDecoBridgeRoom::paint(level);

	// Java dereferences spaceRect (null before paint()); after the base paint
	// it is always set.
	if (spaceRect == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"RegionDecoBridgeExitRoom::paint(): spaceRect is null");
	}

	int exit;
	bool valid;
	do {
		valid = true;
		exit = level.pointToCell(random(2));

		if (spaceRect->inside(level.cellToPoint(exit))) {
			valid = false;
		} else {
			for (int i : PathFinder::NEIGHBOURS8) {
				if (mapAt(level, exit + i) == Terrain::REGION_DECO_ALT) {
					valid = false;
				}
			}
		}
	} while (!valid);

	Painter::set(level, exit, Terrain::EXIT);
	level.transitions.add(spd::makeRef<features::LevelTransition>(
		level, exit, features::LevelTransition::Type::REGULAR_EXIT));
}

// Java: @Override public boolean canPlaceCharacter(Point p, Level l)
// (:75-78)
bool RegionDecoBridgeExitRoom::canPlaceCharacter(
	const spd::game::com::watabou::utils::Point& p, Level& l) const {
	return RegionDecoBridgeRoom::canPlaceCharacter(p, l) &&
	       l.pointToCell(p) != l.exit();
}

const char* RegionDecoBridgeExitRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py). The name is a
// LITERAL on purpose: the generator only recognises string-literal
// registrations.
namespace {

const bool kRegisteredRegionDecoBridgeExitRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit."
	"RegionDecoBridgeExitRoom",
	RegionDecoBridgeExitRoom);

}  // namespace

}  // namespace exit
}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
