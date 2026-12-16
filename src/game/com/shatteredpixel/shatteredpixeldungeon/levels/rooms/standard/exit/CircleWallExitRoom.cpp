// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.
// CircleWallExitRoom (SPN v4.0.3). See CircleWallExitRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/exit/CircleWallExitRoom.h"

#include <cstdint>

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/LevelTransition.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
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
namespace exit {

using spd::game::com::watabou::utils::PathFinder;
using spd::game::com::watabou::utils::Point;
using spd::game::com::watabou::utils::Random;

using painters::Painter;

namespace {

// Java map[...] throws on a bad index; C++ vector[] would be UB.
int32_t& mapAt(Level& level, int cell) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.map.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"CircleWallExitRoom: map index %d, map %d", cell,
			static_cast<int>(level.map.size()));
	}
	return level.map[static_cast<size_t>(cell)];
}

}  // namespace

// CONSTRUCTOR DEVIATION: Java's initialiser draws once with this class's
// {0,1,0} table. CircleWallRoom's C++ constructor already made that single
// draw with its own table and offers no DeferSizeCat entry point, so a second
// setSizeCat() here would desync the RNG. Keep the base draw.
CircleWallExitRoom::CircleWallExitRoom() : CircleWallRoom(CircleWallRoom::DeferSizeCat{}) {
	setSizeCat();
}

// Java: @Override public int minWidth() { return Math.max(super.minWidth(), 11); }
// (:36-39)
int CircleWallExitRoom::minWidth() const {
	return spd::Math::max(CircleWallRoom::minWidth(), 11);
}

// Java: @Override public int minHeight() (:41-43)
int CircleWallExitRoom::minHeight() const {
	return spd::Math::max(CircleWallRoom::minHeight(), 11);
}

// Java: @Override public float[] sizeCatProbs() { return new float[]{0, 1, 0}; }
// (:46-48)
std::array<float, 3> CircleWallExitRoom::sizeCatProbs() const {
	return {0.0f, 1.0f, 0.0f};
}

// Java: @Override public boolean isExit() { return true; } (:51-53)
bool CircleWallExitRoom::isExit() const {
	return true;
}

// Java: @Override public void paint(Level level) (:56-85)
void CircleWallExitRoom::paint(Level& level) {
	CircleWallRoom::paint(level);

	Point p = center();

	const int cell = level.pointToCell(p);
	for (int i : PathFinder::NEIGHBOURS8) {
		if (mapAt(level, cell + 2 * i) == Terrain::WALL) {
			Painter::set(level, cell + i, Terrain::EMPTY);
		}
	}
	Painter::set(level, p, Terrain::EXIT);
	level.transitions.add(spd::makeRef<features::LevelTransition>(
		level, level.pointToCell(p),
		features::LevelTransition::Type::REGULAR_EXIT));

	int xDir = 0, yDir = 0;
	if (Random::Int(2) == 0) {
		xDir = Random::Int(2) == 0 ? 1 : -1;
	} else {
		yDir = Random::Int(2) == 0 ? 1 : -1;
	}

	p.x += 2 * xDir;
	p.y += 2 * yDir;

	while (mapAt(level, level.pointToCell(p)) == Terrain::WALL) {
		Painter::set(level, p, Terrain::EMPTY);
		p.x += xDir;
		p.y += yDir;
	}
}

// Java: @Override public boolean canPlaceCharacter(Point p, Level l)
// (:88-90)
bool CircleWallExitRoom::canPlaceCharacter(const Point& p, Level& l) const {
	return CircleWallRoom::canPlaceCharacter(p, l) &&
	       l.pointToCell(p) != l.exit();
}

const char* CircleWallExitRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py). The name is a
// LITERAL on purpose: the generator only recognises string-literal
// registrations.
namespace {

const bool kRegisteredCircleWallExitRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit."
	"CircleWallExitRoom",
	CircleWallExitRoom);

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
