// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.
// CellBlockExitRoom (SPN v4.0.3). See CellBlockExitRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/exit/CellBlockExitRoom.h"

#include <cstdint>

#include "compat/compat.h"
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
using spd::game::com::watabou::utils::Point;

using painters::Painter;

namespace {

// Java map[...] throws on a bad index; C++ vector[] would be UB.
int32_t& mapAt(Level& level, int cell) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.map.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"CellBlockExitRoom: map index %d, map %d", cell,
			static_cast<int>(level.map.size()));
	}
	return level.map[static_cast<size_t>(cell)];
}

}  // namespace

// CONSTRUCTOR DEVIATION: Java's initialiser draws once with this class's
// {0,1,0} table. CellBlockRoom's C++ constructor already made that single draw
// with its own table and offers no DeferSizeCat entry point, so a second
// setSizeCat() here would desync the RNG. Keep the base draw.
CellBlockExitRoom::CellBlockExitRoom() : CellBlockRoom(CellBlockRoom::DeferSizeCat{}) {
	setSizeCat();
}

// Java: @Override public float[] sizeCatProbs() { return new float[]{0, 1, 0}; }
// (:34-37)
std::array<float, 3> CellBlockExitRoom::sizeCatProbs() const {
	return {0.0f, 1.0f, 0.0f};
}

// Java: @Override public boolean isExit() { return true; } (:39-42)
bool CellBlockExitRoom::isExit() const {
	return true;
}

// Java: @Override public void paint(Level level) (:44-69)
void CellBlockExitRoom::paint(Level& level) {
	CellBlockRoom::paint(level);

	while (true) {
		Point p = random(3);

		if (mapAt(level, level.pointToCell(p)) == Terrain::EMPTY_SP) {
			bool valid = true;
			for (int i : PathFinder::NEIGHBOURS8) {
				if (mapAt(level, level.pointToCell(p) + i) == Terrain::DOOR) {
					valid = false;
				}
			}

			if (valid) {
				// Java names this local `entrance` even though it is the exit.
				const int entrance = level.pointToCell(p);
				Painter::set(level, entrance, Terrain::EXIT);

				level.transitions.add(spd::makeRef<features::LevelTransition>(
					level, entrance,
					features::LevelTransition::Type::REGULAR_EXIT));
				return;
			}
		}
	}
}

// Java: @Override public boolean canPlaceCharacter(Point p, Level l)
// (:71-74)
bool CellBlockExitRoom::canPlaceCharacter(
	const Point& p, Level& l) const {
	return CellBlockRoom::canPlaceCharacter(p, l) &&
	       l.pointToCell(p) != l.exit();
}

const char* CellBlockExitRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py). The name is a
// LITERAL on purpose: the generator only recognises string-literal
// registrations.
namespace {

const bool kRegisteredCellBlockExitRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit."
	"CellBlockExitRoom",
	CellBlockExitRoom);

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
