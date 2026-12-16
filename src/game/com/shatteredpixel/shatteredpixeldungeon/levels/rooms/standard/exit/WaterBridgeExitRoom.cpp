// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.
// WaterBridgeExitRoom (SPN v4.0.3). See WaterBridgeExitRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/exit/WaterBridgeExitRoom.h"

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

// Java: @Override public int minWidth() { return Math.max(7, super.minWidth()); }
// (:35-38)
int WaterBridgeExitRoom::minWidth() const {
	return spd::Math::max(7, WaterBridgeRoom::minWidth());
}

// Java: @Override public int minHeight() (:40-42)
int WaterBridgeExitRoom::minHeight() const {
	return spd::Math::max(7, WaterBridgeRoom::minHeight());
}

// Java: @Override public boolean isExit() { return true; } (:45-47)
bool WaterBridgeExitRoom::isExit() const {
	return true;
}

// Java: @Override public void paint(Level level) (:50-65)
void WaterBridgeExitRoom::paint(Level& level) {
	WaterBridgeRoom::paint(level);

	// Java dereferences spaceRect (null before paint()); after the base paint
	// it is always set.
	if (!spaceRect.has_value()) {
		spd::throwJavaException(
			"NullPointerException",
			"WaterBridgeExitRoom::paint(): spaceRect is null");
	}

	int exit;
	do {
		exit = level.pointToCell(random(2));
	} while (spaceRect->inside(level.cellToPoint(exit)) ||
	         level.findMob(exit) != nullptr);

	for (int i : PathFinder::NEIGHBOURS8) {
		Painter::set(level, exit + i, Terrain::EMPTY);
	}

	Painter::set(level, exit, Terrain::EXIT);
	level.transitions.add(spd::makeRef<features::LevelTransition>(
		level, exit, features::LevelTransition::Type::REGULAR_EXIT));
}

// Java: @Override public boolean canPlaceCharacter(Point p, Level l)
// (:68-70)
bool WaterBridgeExitRoom::canPlaceCharacter(
	const spd::game::com::watabou::utils::Point& p, Level& l) const {
	return WaterBridgeRoom::canPlaceCharacter(p, l) &&
	       l.pointToCell(p) != l.exit();
}

const char* WaterBridgeExitRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py). The name is a
// LITERAL on purpose: the generator only recognises string-literal
// registrations.
namespace {

const bool kRegisteredWaterBridgeExitRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit."
	"WaterBridgeExitRoom",
	WaterBridgeExitRoom);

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
