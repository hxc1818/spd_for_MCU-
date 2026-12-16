// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.
// HallwayExitRoom (SPN v4.0.3). See HallwayExitRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/exit/HallwayExitRoom.h"

#include <cstdint>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/LevelTransition.h"
#include "game/com/watabou/utils/Point.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {
namespace exit {

using spd::game::com::watabou::utils::Point;

namespace {

// Java map[...] throws on a bad index; C++ vector[] would be UB.
int32_t& mapAt(Level& level, int cell) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.map.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"HallwayExitRoom: map index %d, map %d", cell,
			static_cast<int>(level.map.size()));
	}
	return level.map[static_cast<size_t>(cell)];
}

}  // namespace

// Java: @Override public boolean isExit() { return true; } (:33-36)
bool HallwayExitRoom::isExit() const {
	return true;
}

// Java: @Override public void paint(Level level) (:38-51)
void HallwayExitRoom::paint(Level& level) {
	HallwayRoom::paint(level);

	int exit = -1;
	for (const Point& p : getPoints()) {
		if (mapAt(level, level.pointToCell(p)) == Terrain::EXIT) {
			exit = level.pointToCell(p);
			break;
		}
	}
	level.transitions.add(spd::makeRef<features::LevelTransition>(
		level, exit, features::LevelTransition::Type::REGULAR_EXIT));
}

// Java: @Override public boolean canPlaceCharacter(Point p, Level l)
// (:53-56)
bool HallwayExitRoom::canPlaceCharacter(const Point& p, Level& l) const {
	return HallwayRoom::canPlaceCharacter(p, l) &&
	       l.pointToCell(p) != l.exit();
}

const char* HallwayExitRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py). The name is a
// LITERAL on purpose: the generator only recognises string-literal
// registrations.
namespace {

const bool kRegisteredHallwayExitRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit."
	"HallwayExitRoom",
	HallwayExitRoom);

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
