// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.
// LibraryHallExitRoom (SPN v4.0.3). See LibraryHallExitRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/exit/LibraryHallExitRoom.h"

#include <cstdint>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/LevelTransition.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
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

using painters::Painter;

namespace {

// Java map[...] throws on a bad index; C++ vector[] would be UB.
int32_t& mapAt(Level& level, int cell) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.map.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"LibraryHallExitRoom: map index %d, map %d", cell,
			static_cast<int>(level.map.size()));
	}
	return level.map[static_cast<size_t>(cell)];
}

}  // namespace

// Java: @Override public boolean isExit() { return true; } (:33-36)
bool LibraryHallExitRoom::isExit() const {
	return true;
}

// Java: @Override public void paint(Level level) (:38-54)
void LibraryHallExitRoom::paint(Level& level) {
	LibraryHallRoom::paint(level);

	while (true) {
		Point p = random(2);

		if (mapAt(level, level.pointToCell(p)) == Terrain::REGION_DECO) {
			const int exit = level.pointToCell(p);
			Painter::set(level, exit, Terrain::EXIT);

			level.transitions.add(spd::makeRef<features::LevelTransition>(
				level, exit, features::LevelTransition::Type::REGULAR_EXIT));
			return;
		}
	}
}

// Java: @Override public boolean canPlaceCharacter(Point p, Level l)
// (:56-59)
bool LibraryHallExitRoom::canPlaceCharacter(const Point& p, Level& l) const {
	return LibraryHallRoom::canPlaceCharacter(p, l) &&
	       l.pointToCell(p) != l.exit();
}

const char* LibraryHallExitRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py). The name is a
// LITERAL on purpose: the generator only recognises string-literal
// registrations.
namespace {

const bool kRegisteredLibraryHallExitRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit."
	"LibraryHallExitRoom",
	LibraryHallExitRoom);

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
