// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.
// PillarsExitRoom (SPN v4.0.3). See PillarsExitRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/exit/PillarsExitRoom.h"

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

using painters::Painter;

namespace {

// Java map[...] throws on a bad index; C++ vector[] would be UB.
int32_t& mapAt(Level& level, int cell) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.map.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"PillarsExitRoom: map index %d, map %d", cell,
			static_cast<int>(level.map.size()));
	}
	return level.map[static_cast<size_t>(cell)];
}

}  // namespace

// CONSTRUCTOR DEVIATION: Java's initialiser draws once with this class's
// {3,1,0} table. PillarsRoom's C++ constructor already made that single draw
// with its own table and offers no DeferSizeCat entry point, so a second
// setSizeCat() here would desync the RNG. Keep the base draw.
PillarsExitRoom::PillarsExitRoom() : PillarsRoom(PillarsRoom::DeferSizeCat{}) {
	setSizeCat();
}

// Java: @Override public float[] sizeCatProbs() { return new float[]{3, 1, 0}; }
// (:34-37)
std::array<float, 3> PillarsExitRoom::sizeCatProbs() const {
	return {3.0f, 1.0f, 0.0f};
}

// Java: @Override public boolean isExit() { return true; } (:39-42)
bool PillarsExitRoom::isExit() const {
	return true;
}

// Java: @Override public void paint(Level level) (:44-65)
void PillarsExitRoom::paint(Level& level) {
	PillarsRoom::paint(level);

	int exit;
	bool valid;
	do {
		exit = level.pointToCell(random(2));
		valid = true;

		for (int i : PathFinder::NEIGHBOURS4) {
			if (i == -level.width()) continue;
			if (mapAt(level, exit + i) == Terrain::WALL) {
				valid = false;
			}
		}
	} while (level.findMob(exit) != nullptr ||
	         mapAt(level, exit) == Terrain::WALL || !valid);
	Painter::set(level, exit, Terrain::EXIT);

	level.transitions.add(spd::makeRef<features::LevelTransition>(
		level, exit, features::LevelTransition::Type::REGULAR_EXIT));
}

// Java: @Override public boolean canPlaceCharacter(Point p, Level l)
// (:67-70)
bool PillarsExitRoom::canPlaceCharacter(
	const spd::game::com::watabou::utils::Point& p, Level& l) const {
	return PillarsRoom::canPlaceCharacter(p, l) &&
	       l.pointToCell(p) != l.exit();
}

const char* PillarsExitRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py). The name is a
// LITERAL on purpose: the generator only recognises string-literal
// registrations.
namespace {

const bool kRegisteredPillarsExitRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit."
	"PillarsExitRoom",
	PillarsExitRoom);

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
